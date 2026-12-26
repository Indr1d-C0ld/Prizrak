// Il rientro (1.4.0, nodo 108, regola tavolo_108; docs/05 §7, §8.1, §12; dossier 40 §4, §5, R14, R19, R20, R24, R25, R28; decisioni C5 e C8). Dopo
// il volo, se ci sono fotogrammi da leggere: il rapporto rapido dell'equipaggio (un modulo battuto a macchina, da elenchi, che si può saltare), lo
// sviluppo (un salto di 30–60 min: l'ora del rapporto va avanti, l'orologio del tavolo resta fermo nelle missioni singole), il tavolo luminoso
// (strisce per sensore, lenti, lampo col fascicolo, termico in negativo, marcatura), la velina e lo schema di ricognizione. Poi il debriefing,
// sulla pagina FOTO al rullo VAL: il valore dell'informazione voce per voce, fuori dal voto e dall'esito.
//
// Tutto questo sta dentro la fase del debriefing e fuori dalla simulazione: il volo è finito. Il lavoro del tavolo non è un comando di volo e non
// va sul nastro; si conserva in un file accanto al nastro (.tav), e si rigioca rigiocando il nastro (gli stessi fotogrammi) e rileggendo il file.
// Le formule stanno in tavolo_luminoso.cpp.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "fogli.hpp"
#include "scena_missione.hpp"
#include "tavolo.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {

std::string maiuscole_t(std::string s) {
    static const std::pair<const char*, const char*> ACCENTI[] = {{"à", "À"}, {"è", "È"}, {"é", "É"}, {"ì", "Ì"}, {"ò", "Ò"}, {"ù", "Ù"}};
    for (const auto& [a, b] : ACCENTI)
        for (std::size_t k = s.find(a); k != std::string::npos; k = s.find(a, k)) s.replace(k, std::string(a).size(), b);
    for (char& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    for (char& c : s)
        if (c == '_') c = ' ';
    return s;
}

std::string taglia(const Carattere& f, std::string s, int larghezza) {
    if (f.misura(s) <= larghezza) return s;
    while (!s.empty() && f.misura(s + ".") > larghezza) {
        s.pop_back();
        while (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0x80) s.pop_back();
        if (!s.empty() && (static_cast<unsigned char>(s.back()) & 0xC0) == 0xC0) s.pop_back();
    }
    return s + ".";
}

// a capo sulla larghezza vera del carattere, a parole intere (come a_capo_px del debriefing)
std::vector<std::string> a_capo_px(const Carattere& f, const std::string& testo, int larghezza) {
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

bool dentro(const Rettangolo& r, int x, int y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }

const char* nome_livello(LetturaFkp l) {
    switch (l) {
        case LetturaFkp::rilevato: return "RILEVATO";
        case LetturaFkp::riconosciuto: return "RICONOSCIUTO";
        case LetturaFkp::identificato: return "IDENTIFICATO";
        default: return "NIENTE";
    }
}

using fogli::tinta8;
using tavolo::X_CAMPI, tavolo::W_CAMPI;   // dove stanno le cose: disposizioni.hpp
constexpr int RIGHE_RAPIDO = 4;
constexpr Rettangolo FOGLIO_RAPIDO = tavolo::RAPIDO, SALTA_RAPIDO = tavolo::SALTA, CONSEGNA_RAPIDO = tavolo::CONSEGNA;

// l'ingrandimento del fotogramma sul tavolo: intero, il più grande che sta nel riquadro (1.13.0)
int ingrandimento_foto(const FotoTavolo& f, const Rettangolo& r) { return f.w > 0 && f.h > 0 ? std::max(1, std::min(r.w / f.w, r.h / f.h)) : 1; }

// Un clic sul fotogramma, in punti del fotogramma. Fino alla 1.12.0 il fotogramma stava in 400 × 300, e una marca poteva cadere solo in mezzo a un punto
// di quel foglio: si conta ancora su quella griglia, e la stessa marca scrive lo stesso .tav
double punto_del_foglio(int punti, double scala, int lato, const FotoTavolo& f) {
    const double s0 = std::min(400.0 / f.w, 300.0 / f.h);
    const int k = static_cast<int>(std::floor((punti + 0.5) / scala * s0));
    return (std::clamp(k, 0, static_cast<int>(lato * s0) - 1) + 0.5) / s0;
}

// il piano illuminato: la cornice d'acciaio con le viti e il vetro opalino, più chiaro in mezzo, dove stanno i tubi
void vetro(Tela& t, const Rettangolo& r) {
    static thread_local std::vector<std::uint8_t> pronto;
    if (pronto.empty()) {
        pronto.resize(static_cast<std::size_t>(r.w) * r.h);
        for (int y = 0; y < r.h; ++y)
            for (int x = 0; x < r.w; ++x) {
                const int bordo = std::min(std::min(x, y), std::min(r.w - 1 - x, r.h - 1 - y));
                std::uint8_t c;
                if (bordo < 3) c = fogli::sfuma(r.x + x, r.y + y, fogli::ACCIAIO, (x + y < (r.w + r.h) / 2 ? 5.6 : 3.2) - bordo * 0.9, 0, 7);
                else {
                    const double tubo = std::cos((y - r.h * 0.5) / r.h * 6.0 * std::numbers::pi);   // tre tubi al neon, orizzontali
                    const double lati = std::max(0.0, 1.0 - bordo / 60.0);
                    c = fogli::sfuma(r.x + x, r.y + y, tinta::FOGLIO, 14.6 + 0.5 * tubo - 2.6 * lati * lati, 10, 15);
                }
                pronto[static_cast<std::size_t>(y) * r.w + x] = c;
            }
    }
    for (int y = 0; y < r.h; ++y) std::copy_n(pronto.begin() + static_cast<std::ptrdiff_t>(y) * r.w, r.w, t.riga(r.y + y) + r.x);
    if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
}

// una striscia di pellicola: la base scura, la perforazione da cui passa la luce del piano, il filo di lume in cima
void pellicola(Tela& t, const Rettangolo& r) {
    if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::NERI + 1);
    t.linea_orizzontale(r.x, r.x + r.w - 1, r.y, blocco::NERI + 4);
    t.linea_orizzontale(r.x, r.x + r.w - 1, r.y + r.h - 1, blocco::NERI);
    for (int x = r.x + 4; x + 5 < r.x + r.w; x += 8)
        for (const int y : {r.y + 2, r.y + r.h - 5}) {
            t.rettangolo_pieno(x, y, 5, 3, tinta8(tinta::FOGLIO + 13));
            t.pixel(x, y, blocco::NERI + 3), t.pixel(x + 4, y, blocco::NERI + 3), t.pixel(x, y + 2, blocco::NERI + 3), t.pixel(x + 4, y + 2, blocco::NERI + 3);
        }
}

}  // namespace

// --- i dati e i fotogrammi ---

const DatiTavolo& ScenaMissione::dati_tavolo() const {
    if (!dati_tavolo_letti_) {
        dati_tavolo_ = DatiTavolo::carica(dati_ + "/sensori/tavolo.toml");
        dati_tavolo_letti_ = true;
    }
    return dati_tavolo_;
}

std::vector<FotoTavolo> ScenaMissione::foto_del_tavolo() const {
    std::vector<FotoTavolo> r;
    if (volo_->regole().fkp_105) {
        const auto& v = volo_->fotogrammi_fkp();
        for (std::size_t i = 0; i < v.size(); ++i) {
            const FotogrammaFkp& f = v[i];
            FotoTavolo q;
            q.rullo = RulloTavolo::fkp, q.indice = static_cast<int>(i), q.numero = f.numero, q.t = f.t, q.grado = f.grado, q.grd_m = f.grd_m, q.grd_perp_m = f.grd_perp_m;
            q.distanza_m = f.distanza_m, q.termico = f.canale == 2, q.cielo = f.cielo || !f.torretta_fuori, q.w = f.w, q.h = f.h, q.grigi = &f.grigi, q.oggetti = &f.oggetti;
            q.camera = f.camera, q.cx = f.cx, q.cy = f.cy;
            q.pellicola_mm = 25.0;   // il fotogramma del ФКП-ЕУ, 25 × 25 mm [A] (dossier 40 §2.1)
            r.push_back(q);
        }
    }
    if (volo_->regole().rakurs_106) {
        int conta[RULLI_TAVOLO] = {};
        for (const FotogrammaRakurs& f : volo_->fotogrammi_rakurs()) {
            if (f.sensore == SensoreRakurs::elint) continue;
            FotoTavolo q;
            q.rullo = f.sensore == SensoreRakurs::panoramica ? RulloTavolo::panoramica : f.sensore == SensoreRakurs::obliqua ? RulloTavolo::obliqua : RulloTavolo::ir;
            q.indice = conta[static_cast<int>(q.rullo)]++;
            q.numero = f.numero, q.t = f.t, q.grado = f.grado, q.grd_m = f.grd_m, q.grd_perp_m = f.grd_perp_m, q.distanza_m = f.distanza_m;
            q.termico = q.rullo == RulloTavolo::ir, q.cielo = f.cielo, q.w = f.w, q.h = f.h, q.grigi = &f.grigi, q.oggetti = &f.oggetti, q.camera = f.camera, q.cx = f.cx, q.cy = f.cy;
            // la scala della velina: 286 mm di traverso la panoramica (68 × 286 mm, R6 [M]), 30 cm l'obliqua (dossier 40 §2.2 [M]); l'IR a righe non ha scala
            q.pellicola_mm = q.rullo == RulloTavolo::panoramica ? 286.0 : q.rullo == RulloTavolo::obliqua ? 300.0 : 0.0;
            r.push_back(q);
        }
    }
    return r;
}

bool ScenaMissione::materiale_del_volo() const {
    if (volo_->regole().fkp_105 && !volo_->fotogrammi_fkp().empty()) return true;
    if (volo_->regole().rakurs_106)
        for (const FotogrammaRakurs& f : volo_->fotogrammi_rakurs())
            if (f.sensore != SensoreRakurs::elint) return true;
    return false;
}

TempiRientro ScenaMissione::tempi_del_rientro() const {
    return tempi_rientro(partenza_s() + missione_->tempo(), volo_->seme_sortita() ^ 0x108ull, dati_tavolo());
}

std::vector<std::string> ScenaMissione::tipi_tavolo() const {
    std::vector<std::string> r;
    const FascicoloBersaglio& fa = volo_->fascicolo_bersaglio();
    if (fa.c_e)
        for (const ElementoFasc& e : fa.elementi)
            if (std::find(r.begin(), r.end(), e.nome) == r.end()) r.push_back(e.nome);
    return r;
}

Visti ScenaMissione::visti_del_volo() const {
    std::vector<std::pair<int, std::string>> q;
    const RegistroProve prove = volo_->prove();   // una copia: le sue righe devono restare vive
    for (const Indizio& i : prove.indizi())
        if (i.chi != ParteProva::patto) q.emplace_back(i.grado, i.chiave);
    return visti_da_prove(q);
}

std::vector<MarcaTavolo> ScenaMissione::marche_tavolo() const {
    std::vector<MarcaTavolo> m = tavolo_.marche;
    if (tavolo_.interprete) {
        const auto foto = foto_del_tavolo();
        const auto in = marche_interprete(foto, volo_->dati_fkp(), dati_tavolo(), gradino_del_volo() != Gradino::guerra_fredda, volo_->seme_sortita() ^ 0x1962ull, tipi_tavolo());
        m.insert(m.end(), in.begin(), in.end());
    }
    return m;
}

ValoreInformazione ScenaMissione::valore_informazione() const {
    const auto foto = foto_del_tavolo();
    ContestoValore c;
    c.fascicolo = &volo_->fascicolo_bersaglio();
    c.tempi = tempi_del_rientro();
    c.partenza_s = partenza_s();
    c.visti = visti_del_volo();
    c.gradino = gradino_del_volo();
    if (!tavolo_.rapido_saltato) c.rapido = tavolo_.rapido;
    return valuta(foto, marche_tavolo(), c, dati_tavolo(), volo_->dati_fkp());
}

std::string ScenaMissione::riga_valore() const {
    // 1.5.1: una ricognizione vale sugli EEI (nodo 109) e dà l'esito e il voto; le altre missioni hanno il valore del nodo 108
    char b[240];
    if (const auto& g = missione_->giudizio_ricognizione())
        std::snprintf(b, sizeof b, "ricognizione %s, voto %d, valore %.4f su %.1f (somma %.4f, tempestività %.4f, politico %.2f)", nome_esito(missione_->esito()), missione_->voto(), g->totale,
                      g->pieno, g->somma, g->tempestivita, g->politico);
    else {
        const ValoreInformazione v = valore_informazione();
        std::snprintf(b, sizeof b, "valore %.4f (somma %.4f, tempestività %.4f, politico %.2f)", v.totale, v.somma, v.tempestivita, v.politico);
    }
    return b;
}

void ScenaMissione::carica_tavolo(const std::string& file) {
    LavoroTavolo l = LavoroTavolo::carica(file);
    if (l.impronta != registro_.testa.impronta_finale && l.impronta != impronta()) throw std::runtime_error("tavolo: " + file + " non è di questo volo (impronta diversa)");
    tavolo_ = std::move(l);
    rigiudica();   // 1.5.0: una ricognizione si giudica col lavoro del tavolo
}

// --- 1.5.0 (regola ricognizione_109): il giudizio d'una ricognizione dal lavoro del tavolo ---

GiudizioRicognizione ScenaMissione::giudizio_ricognizione() const {
    FattiRicognizione f;
    if (!missione_ || !missione_->ricognizione()) return {};
    f.dati = &missione_->dati().ricognizione;
    const auto foto = foto_del_tavolo();
    const auto marche = marche_tavolo();
    ContestoValore c;
    c.fascicolo = &volo_->fascicolo_bersaglio();
    c.tempi = tempi_del_rientro();
    c.partenza_s = partenza_s();
    c.visti = visti_del_volo();
    c.gradino = gradino_del_volo();
    if (!tavolo_.rapido_saltato) c.rapido = tavolo_.rapido;
    // il valore del nodo 108, una volta per livello: rilevare, riconoscere, identificare
    for (int l = 1; l <= 3; ++l) {
        DatiTavolo d = dati_tavolo();
        d.livello_richiesto = l;
        f.valore[static_cast<std::size_t>(l - 1)] = valuta(foto, marche, c, d, volo_->dati_fkp());
    }
    f.elint = analisi_elint(volo_->righe_elint(), volo_->dati_rakurs(), volo_->seme_sortita());
    // le esche del mondo che le foto lasciavano leggere, e quelle dette esca (una per pezzo, per modello imitato)
    std::map<std::string, std::set<std::string>> viste, dette;
    for (const FotoTavolo& q : foto)
        if (q.oggetti)
            for (const OggettoFkp& o : *q.oggetti)
                if (o.esca && o.lettura >= LetturaFkp::rilevato) viste[o.modello].insert(o.chi);
    const ValoreInformazione& v = f.valore[1];
    for (std::size_t k = 0; k < marche.size() && k < v.esiti.size(); ++k) {
        const MarcaTavolo& m = marche[k];
        const EsitoMarca& e = v.esiti[k];
        if (m.tipo != TIPO_ESCA || e.giudizio != GiudizioMarca::giusta || e.oggetto < 0) continue;
        for (const FotoTavolo& q : foto)
            if (q.rullo == m.rullo && q.indice == m.fotogramma && q.oggetti && e.oggetto < static_cast<int>(q.oggetti->size())) {
                const OggettoFkp& o = (*q.oggetti)[static_cast<std::size_t>(e.oggetto)];
                if (o.esca) dette[o.modello].insert(o.chi);
            }
    }
    for (const auto& [mod, chi] : viste) f.esche_viste.emplace_back(mod, static_cast<int>(chi.size()));
    for (const auto& [mod, chi] : dette) f.esche_dette.emplace_back(mod, static_cast<int>(chi.size()));
    const FascicoloBersaglio& fa = volo_->fascicolo_bersaglio();
    if (fa.c_e) {
        f.fascicolo_x = fa.x, f.fascicolo_y = fa.y, f.fascicolo_fx = fa.fx, f.fascicolo_fy = fa.fy;
        f.fascicolo_spostato = fa.errori.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)];
    }
    for (const DichiarazioneFasc& q : volo_->dichiarazioni())
        f.dichiarazioni.push_back({static_cast<int>(q.verita), q.d == Dichiarazione::e_lui, q.criteri_n, q.criteri_tutti});
    f.visti = c.visti;
    f.gradino = c.gradino;
    f.traccia_s = missione_->traccia_tenuta_s();
    f.aereo_perso = missione_->aereo_perso();
    return giudica_ricognizione(f, dati_tavolo());
}

void ScenaMissione::rigiudica() {
    if (fase_ != Fase::debriefing || !missione_ || !missione_di_ricognizione()) return;
    missione_->giudizio_ricognizione(giudizio_ricognizione());
    if (voto_acceso()) missione_->giudizio_del_gradino(giudica_volo(raccogli_fatti(*missione_, *volo_, gradino_del_volo(), tensione_giudizio_)));
    registro_.testa.esito = static_cast<std::uint8_t>(missione_->esito());
    registro_.testa.voto = static_cast<std::uint8_t>(missione_->voto());
}

void ScenaMissione::salva_tavolo(const std::string& file) const { tavolo_.salva(file); }

std::vector<std::string> ScenaMissione::quadrati_rapido() const {
    std::vector<std::string> r;
    for (const FotoTavolo& f : foto_del_tavolo()) {
        if (f.cielo) continue;
        const std::string q = quadrato_km(f.cx, f.cy);
        if (std::find(r.begin(), r.end(), q) == r.end() && r.size() < 40) r.push_back(q);
    }
    return r;
}

std::vector<double> ScenaMissione::ore_rapido() const {
    std::vector<double> r;
    for (const FotoTavolo& f : foto_del_tavolo()) {
        const double m = std::floor((partenza_s() + f.t) / 60.0) * 60.0 - partenza_s();
        if (std::find(r.begin(), r.end(), m) == r.end() && r.size() < 60) r.push_back(m);
    }
    std::sort(r.begin(), r.end());
    return r;
}

// --- aprire e chiudere ---

void ScenaMissione::apri_rientro(Rientro passo) {
    if (fase_ != Fase::debriefing || passo == Rientro::chiuso) return;
    rientro_ = passo;
    menu_t_ = false;
    avviso_t_.clear();
    if (passo >= Rientro::tavolo) tavolo_.sviluppato = true;
    // il primo rullo che ha fotogrammi
    const auto foto = foto_del_tavolo();
    if (std::none_of(foto.begin(), foto.end(), [&](const FotoTavolo& f) { return f.rullo == rullo_t_; }) && !foto.empty()) rullo_t_ = foto.front().rullo, foto_t_ = 0;
}

void ScenaMissione::chiudi_rientro() {
    rientro_ = Rientro::chiuso;
    tavolo_.chiuso = true;
    menu_t_ = false;
    rigiudica();   // 1.5.0: il rapporto è consegnato, la ricognizione si giudica su di lui
    pagina_d_ = PAGINA_FOTO;
    if (rulli_foto() > RULLO_VALORE) rullo_d_ = RULLO_VALORE;
    valore_riga_ = 0;
    if (!ultimo_replay_.empty()) {
        try {
            salva_tavolo(file_tavolo(ultimo_replay_));
        } catch (const std::exception& e) {
            std::fprintf(stderr, "prizrak: %s\n", e.what());
        }
    }
    rettifica_libretto();   // 1.9.0
    segna_obiettivi(false);   // 1.10.0: quelli che darebbe adesso; si scrivono quando si lascia il debriefing
}

// --- i comandi ---

void ScenaMissione::passo_rientro(const ComandiBanco& c) {
    const bool sx = c.volo.dir_x != dir_x_t_ && c.volo.dir_x != 0;
    // Esc: indietro d'un passo. Il menù della marca si chiude; il rapporto rapido si salta; dal tavolo si va al debriefing
    if (c.indietro) {
        if (rientro_ == Rientro::tavolo && menu_t_) menu_t_ = false;
        else if (rientro_ == Rientro::rapido) tavolo_.rapido.clear(), tavolo_.rapido_saltato = true, tavolo_.rapido_fatto = false, rientro_ = Rientro::sviluppo;
        else if (rientro_ == Rientro::sviluppo) tavolo_.sviluppato = true, rientro_ = Rientro::tavolo;
        else if (rientro_ == Rientro::tavolo) chiudi_rientro();
        else if (rientro_ == Rientro::velina) rientro_ = Rientro::tavolo;
        else if (rientro_ == Rientro::schema) rientro_ = Rientro::velina;
        dir_x_t_ = c.volo.dir_x, dir_y_t_ = c.volo.dir_y;
        return;
    }
    switch (rientro_) {
        case Rientro::rapido: comandi_rapido(c); break;
        case Rientro::sviluppo:
            if (c.conferma || c.clic.tipo == ClicSchermo::Tipo::sinistro) tavolo_.sviluppato = true, rientro_ = Rientro::tavolo;
            break;
        case Rientro::tavolo: comandi_tavolo(c); break;
        case Rientro::velina:
            if (sx) velina_t_ += c.volo.dir_x;
            if (c.mfd_tasto == 9) rientro_ = Rientro::tavolo;
            else if (c.conferma) rientro_ = Rientro::schema;
            break;
        case Rientro::schema:
            if (c.mfd_tasto == 9) rientro_ = Rientro::velina;
            else if (c.conferma) chiudi_rientro();
            break;
        case Rientro::chiuso: break;
    }
    dir_x_t_ = c.volo.dir_x, dir_y_t_ = c.volo.dir_y;
}

void ScenaMissione::comandi_rapido(const ComandiBanco& c) {
    const DatiFkp& df = volo_->dati_fkp();
    const auto quadrati = quadrati_rapido();
    const auto ore = ore_rapido();
    if (tavolo_.rapido.size() < RIGHE_RAPIDO) tavolo_.rapido.resize(RIGHE_RAPIDO);
    const auto cambia = [&](int riga, int campo, int verso) {
        RigaRapido& r = tavolo_.rapido[static_cast<std::size_t>(riga)];
        const bool fasc = volo_->fascicolo_bersaglio().c_e;
        switch (campo) {
            case 0: {
                std::vector<int> v{-1};
                if (fasc) v.push_back(0);
                v.push_back(1);
                auto it = std::find(v.begin(), v.end(), r.bersaglio);
                const int k = it == v.end() ? 0 : static_cast<int>(it - v.begin());
                r.bersaglio = v[static_cast<std::size_t>((k + verso + static_cast<int>(v.size())) % static_cast<int>(v.size()))];
                break;
            }
            case 1: {
                const int n = static_cast<int>(df.classi.size()) + 1;
                int k = 0;
                for (int i = 0; i < static_cast<int>(df.classi.size()); ++i)
                    if (df.classi[static_cast<std::size_t>(i)].nome == r.classe) k = i + 1;
                k = (k + verso + n) % n;
                r.classe = k == 0 ? std::string{} : df.classi[static_cast<std::size_t>(k - 1)].nome;
                break;
            }
            case 2: {
                const int n = static_cast<int>(quadrati.size()) + 1;
                int k = 0;
                for (int i = 0; i < static_cast<int>(quadrati.size()); ++i)
                    if (quadrati[static_cast<std::size_t>(i)] == r.quadrato) k = i + 1;
                k = (k + verso + n) % n;
                r.quadrato = k == 0 ? std::string{} : quadrati[static_cast<std::size_t>(k - 1)];
                break;
            }
            default: {
                const int n = static_cast<int>(ore.size()) + 1;
                int k = 0;
                for (int i = 0; i < static_cast<int>(ore.size()); ++i)
                    if (ore[static_cast<std::size_t>(i)] == r.ora_s) k = i + 1;
                k = (k + verso + n) % n;
                r.ora_s = k == 0 ? 0.0 : ore[static_cast<std::size_t>(k - 1)];
                break;
            }
        }
    };
    if (c.volo.dir_y != dir_y_t_ && c.volo.dir_y != 0) riga_rapido_ = std::clamp(riga_rapido_ + (c.volo.dir_y > 0 ? -1 : 1), 0, RIGHE_RAPIDO - 1);
    if (c.volo.dir_x != dir_x_t_ && c.volo.dir_x != 0) campo_rapido_ = std::clamp(campo_rapido_ + c.volo.dir_x, 0, 3);
    if (c.bersaglio != 0) cambia(riga_rapido_, campo_rapido_, c.bersaglio);
    if (c.mfd_tasto >= 0 && c.mfd_tasto <= 3) campo_rapido_ = c.mfd_tasto, cambia(riga_rapido_, campo_rapido_, 1);
    const auto consegna = [&](bool salta) {
        // si tengono le righe scritte; senza nessuna, il rapporto vale come saltato
        std::vector<RigaRapido> scritte;
        for (const RigaRapido& r : tavolo_.rapido)
            if (r.bersaglio != -1 || !r.classe.empty() || !r.quadrato.empty()) scritte.push_back(r);
        tavolo_.rapido = salta ? std::vector<RigaRapido>{} : scritte;
        tavolo_.rapido_saltato = salta || scritte.empty();
        tavolo_.rapido_fatto = !tavolo_.rapido_saltato;
        rientro_ = Rientro::sviluppo;
    };
    if (c.mfd_tasto == 9) return consegna(true);
    if (c.conferma) return consegna(false);
    if (c.clic.tipo != ClicSchermo::Tipo::sinistro) return;
    if (dentro(SALTA_RAPIDO, c.clic.x, c.clic.y)) return consegna(true);
    if (dentro(CONSEGNA_RAPIDO, c.clic.x, c.clic.y)) return consegna(false);
    for (int riga = 0; riga < RIGHE_RAPIDO; ++riga)
        for (int k = 0; k < 4; ++k) {
            const Rettangolo r = tavolo::campo(riga, k);
            if (!dentro(r, c.clic.x, c.clic.y)) continue;
            riga_rapido_ = riga, campo_rapido_ = k;
            cambia(riga, k, c.clic.x < r.x + r.w / 2 ? -1 : 1);
            return;
        }
}

Rettangolo ScenaMissione::riquadro_foto_tavolo() const {
    const auto foto = foto_del_tavolo();
    for (const FotoTavolo& f : foto)
        if (f.rullo == rullo_t_ && f.indice == foto_t_ && f.w > 0 && f.h > 0) {
            const int s = ingrandimento_foto(f, TAVOLO_FOTO), w = f.w * s, h = f.h * s;
            return {TAVOLO_FOTO.x + (TAVOLO_FOTO.w - w) / 2, TAVOLO_FOTO.y + (TAVOLO_FOTO.h - h) / 2, w, h};
        }
    return TAVOLO_FOTO;
}

double ScenaMissione::scala_foto_tavolo() const {
    for (const FotoTavolo& f : foto_del_tavolo())
        if (f.rullo == rullo_t_ && f.indice == foto_t_ && f.w > 0 && f.h > 0) return ingrandimento_foto(f, TAVOLO_FOTO);
    return 1.0;
}

// 1.13.0: una striscia bassa (la panoramica, l'infrarosso) lascia posto al fotogramma prima, sopra, e a quello dopo, sotto. −1 prima, 1 dopo
Rettangolo ScenaMissione::foto_accanto(int verso) const {
    const Rettangolo r = riquadro_foto_tavolo();
    if (r.h * 3 + 48 > TAVOLO_FOTO.h) return {};
    return {r.x, r.y + verso * (r.h + 24), r.w, r.h};
}

void ScenaMissione::lente_tavolo(double u, double v, int ingrandimento) {
    lente_u_ = u, lente_v_ = v, ingr_t_ = std::max(ingrandimento, 0);
}

void ScenaMissione::comandi_tavolo(const ComandiBanco& c) {
    const auto foto = foto_del_tavolo();
    const DatiTavolo& d = dati_tavolo();
    const DatiFkp& df = volo_->dati_fkp();
    // i rulli che hanno fotogrammi, e l'ELINT se c'è
    std::vector<RulloTavolo> rulli;
    int nel_rullo = 0;
    for (const FotoTavolo& f : foto) {
        if (std::find(rulli.begin(), rulli.end(), f.rullo) == rulli.end()) rulli.push_back(f.rullo);
        if (f.rullo == rullo_t_) ++nel_rullo;
    }
    const bool elint = volo_->regole().rakurs_106 && !volo_->righe_elint().empty();
    const auto tipi = tipi_tavolo();
    const auto opzioni_livello = 4;   // rilevato, riconosciuto, identificato, esca
    const auto livello_menu = [&]() { return bozza_t_.tipo == TIPO_ESCA ? 3 : static_cast<int>(bozza_t_.livello) - 1; };
    const auto cambia_menu = [&](int riga, int verso) {
        if (riga == 0) {
            const int k = (livello_menu() + verso + opzioni_livello) % opzioni_livello;
            if (k == 3) bozza_t_.livello = LetturaFkp::identificato, bozza_t_.tipo = TIPO_ESCA, bozza_t_.classe.clear();
            else {
                bozza_t_.livello = static_cast<LetturaFkp>(k + 1);
                if (bozza_t_.tipo == TIPO_ESCA) bozza_t_.tipo.clear();
                if (bozza_t_.livello >= LetturaFkp::riconosciuto && bozza_t_.classe.empty() && !df.classi.empty()) bozza_t_.classe = df.classi.front().nome;
                if (bozza_t_.livello == LetturaFkp::identificato && bozza_t_.tipo.empty() && !tipi.empty()) bozza_t_.tipo = tipi.front();
                if (bozza_t_.livello == LetturaFkp::identificato && tipi.empty()) bozza_t_.livello = LetturaFkp::riconosciuto;   // senza sagome non si identifica
            }
        } else if (riga == 1 && bozza_t_.livello >= LetturaFkp::riconosciuto && bozza_t_.tipo != TIPO_ESCA && !df.classi.empty()) {
            int k = 0;
            for (int i = 0; i < static_cast<int>(df.classi.size()); ++i)
                if (df.classi[static_cast<std::size_t>(i)].nome == bozza_t_.classe) k = i;
            const int n = static_cast<int>(df.classi.size());
            bozza_t_.classe = df.classi[static_cast<std::size_t>((k + verso + n) % n)].nome;
        } else if (riga == 2 && bozza_t_.livello == LetturaFkp::identificato && bozza_t_.tipo != TIPO_ESCA && !tipi.empty()) {
            const auto it = std::find(tipi.begin(), tipi.end(), bozza_t_.tipo);
            const int k = it == tipi.end() ? 0 : static_cast<int>(it - tipi.begin()), n = static_cast<int>(tipi.size());
            bozza_t_.tipo = tipi[static_cast<std::size_t>((k + verso + n) % n)];
            bozza_t_.classe = df.classe(bozza_t_.tipo, std::string{}, false).nome;
        } else if (riga == 3) {
            bozza_t_.quanti = std::clamp(bozza_t_.quanti + verso, 1, 999);
        }
    };
    const auto segna = [&]() {
        MarcaTavolo m = bozza_t_;
        m.autore = AutoreMarca::pilota;
        if (m.livello == LetturaFkp::rilevato) m.classe.clear(), m.tipo.clear();
        if (m.livello == LetturaFkp::riconosciuto) m.tipo.clear();
        tavolo_.marche.push_back(m);
        menu_t_ = false;
        avviso_t_ = "SEGNATA";
    };
    const auto togli = [&]() {
        int k = -1;
        double meglio = 10.0;
        for (int i = 0; i < static_cast<int>(tavolo_.marche.size()); ++i) {
            const MarcaTavolo& m = tavolo_.marche[static_cast<std::size_t>(i)];
            if (m.rullo != bozza_t_.rullo || m.fotogramma != bozza_t_.fotogramma) continue;
            const double q = std::hypot(m.u - bozza_t_.u, m.v - bozza_t_.v);
            if (q < meglio) meglio = q, k = i;
        }
        if (k >= 0) tavolo_.marche.erase(tavolo_.marche.begin() + k), avviso_t_ = "MARCA TOLTA";
        menu_t_ = false;
    };
    const auto strumento = [&](int k) {
        if (k >= 0 && k <= 3) {
            const int ingr = d.ingrandimenti[static_cast<std::size_t>(std::min<std::size_t>(static_cast<std::size_t>(k), d.ingrandimenti.size() - 1))];
            ingr_t_ = ingr_t_ == ingr ? 0 : ingr;
            if (ingr_t_ > 0 && lente_u_ < 0.0) {
                const Rettangolo rf = riquadro_foto_tavolo();
                lente_u_ = rf.w / 2.0 / scala_foto_tavolo(), lente_v_ = rf.h / 2.0 / scala_foto_tavolo();
            }
        } else if (k == 4) lampo_t_ = !lampo_t_;
        else if (k == 5) negativo_t_ = !negativo_t_;
        else if (k == 6) tavolo_.grado_visibile = !tavolo_.grado_visibile;
        else if (k == 7) tavolo_.interprete = !tavolo_.interprete;
        else if (k == 9) rientro_ = Rientro::velina, velina_t_ = 0, menu_t_ = false;
    };
    const auto strumento_col_clic = [&]() {   // gli strumenti sono sempre in vista: si toccano anche col menù della marca aperto
        for (const int k : {0, 1, 2, 3, 4, 5, 6, 7, 9})
            if (dentro(tavolo::strumento(k), c.clic.x, c.clic.y)) return strumento(k), true;
        return false;
    };
    const Rettangolo rf = riquadro_foto_tavolo();
    const FotoTavolo* scelta = nullptr;
    for (const FotoTavolo& f : foto)
        if (f.rullo == rullo_t_ && f.indice == foto_t_ && f.w > 0 && f.h > 0) scelta = &f;
    const auto punta = [&]() {   // la bozza va dov'è il clic
        if (!scelta) return;
        bozza_t_.u = punto_del_foglio(c.clic.x - rf.x, scala_foto_tavolo(), scelta->w, *scelta), bozza_t_.v = punto_del_foglio(c.clic.y - rf.y, scala_foto_tavolo(), scelta->h, *scelta);
        lente_u_ = bozza_t_.u, lente_v_ = bozza_t_.v;
    };
    const bool sx = c.volo.dir_x != dir_x_t_ && c.volo.dir_x != 0, sy = c.volo.dir_y != dir_y_t_ && c.volo.dir_y != 0;
    if (menu_t_) {
        if (sy) riga_menu_t_ = std::clamp(riga_menu_t_ + (c.volo.dir_y > 0 ? -1 : 1), 0, 6);
        if (sx) cambia_menu(riga_menu_t_, c.volo.dir_x);
        if (c.bersaglio != 0 && riga_menu_t_ == 3) bozza_t_.quanti = std::clamp(bozza_t_.quanti + 10 * c.bersaglio, 1, 999);
        if (c.conferma) return segna();
        if (c.mfd_tasto == 9) {
            menu_t_ = false;
            return;
        }
        if (c.clic.tipo != ClicSchermo::Tipo::sinistro) return;
        if (dentro(rf, c.clic.x, c.clic.y)) return punta();   // un altro punto: la bozza si sposta lì
        if (strumento_col_clic()) return;
        for (int k = 0; k < 7; ++k) {
            const Rettangolo r = tavolo::voce_marca(k);
            if (!dentro(r, c.clic.x, c.clic.y)) continue;
            if (k <= 3) riga_menu_t_ = k, cambia_menu(k, c.clic.x < mezzo_x(r) ? -1 : 1);
            else if (k == 4) segna();
            else if (k == 5) togli();
            else menu_t_ = false;
            return;
        }
        return;
    }
    // senza il menù: il fotogramma e il rullo, gli strumenti, la marca
    if (sx && nel_rullo > 0) foto_t_ = std::clamp(foto_t_ + c.volo.dir_x, 0, nel_rullo - 1), avviso_t_.clear();
    if (c.bersaglio != 0 && nel_rullo > 0) foto_t_ = std::clamp(foto_t_ + 10 * c.bersaglio, 0, nel_rullo - 1);
    if (sy && !rulli.empty()) {
        // su e giù: il rullo, e in fondo il nastro ELINT
        int k = elint_t_ ? static_cast<int>(rulli.size()) : static_cast<int>(std::find(rulli.begin(), rulli.end(), rullo_t_) - rulli.begin());
        const int n = static_cast<int>(rulli.size()) + (elint ? 1 : 0);
        k = std::clamp(k + (c.volo.dir_y > 0 ? -1 : 1), 0, n - 1);
        elint_t_ = k >= static_cast<int>(rulli.size());
        if (!elint_t_ && rulli[static_cast<std::size_t>(k)] != rullo_t_) rullo_t_ = rulli[static_cast<std::size_t>(k)], foto_t_ = 0;
    }
    if (c.mfd_tasto >= 0) strumento(c.mfd_tasto);
    if (c.conferma) {
        rientro_ = Rientro::velina, velina_t_ = 0;
        return;
    }
    if (c.clic.tipo == ClicSchermo::Tipo::ingrandisci || c.clic.tipo == ClicSchermo::Tipo::riduci) {
        // la rotella cambia la lente
        auto it = std::find(d.ingrandimenti.begin(), d.ingrandimenti.end(), ingr_t_);
        int k = it == d.ingrandimenti.end() ? -1 : static_cast<int>(it - d.ingrandimenti.begin());
        k = std::clamp(k + (c.clic.tipo == ClicSchermo::Tipo::ingrandisci ? 1 : -1), -1, static_cast<int>(d.ingrandimenti.size()) - 1);
        ingr_t_ = k < 0 ? 0 : d.ingrandimenti[static_cast<std::size_t>(k)];
        return;
    }
    if (c.clic.tipo != ClicSchermo::Tipo::sinistro) return;
    // le linguette dei rulli
    if (contiene(tavolo::LINGUETTE, c.clic.x, c.clic.y)) {
        const int n = static_cast<int>(rulli.size()) + (elint ? 1 : 0);
        const int k = (c.clic.x - tavolo::linguetta(0).x) / tavolo::PASSO_LINGUETTA;
        if (k >= 0 && k < n) {
            elint_t_ = k >= static_cast<int>(rulli.size());
            if (!elint_t_ && rulli[static_cast<std::size_t>(k)] != rullo_t_) rullo_t_ = rulli[static_cast<std::size_t>(k)], foto_t_ = 0;
        }
        return;
    }
    if (elint_t_) return;
    // la striscia: un clic su un fotogramma lo sceglie
    if (dentro(TAVOLO_STRISCIA, c.clic.x, c.clic.y) && nel_rullo > 0) {
        foto_t_ = std::clamp(foto_t_ + (c.clic.x - TAVOLO_STRISCIA.x) / tavolo::PASSO_STRISCIA - tavolo::STRISCIA_VISTE / 2, 0, nel_rullo - 1);
        return;
    }
    for (const int verso : {-1, 1})
        if (dentro(foto_accanto(verso), c.clic.x, c.clic.y) && foto_t_ + verso >= 0 && foto_t_ + verso < nel_rullo) {
            foto_t_ += verso;
            return;
        }
    if (dentro(rf, c.clic.x, c.clic.y)) {
        // la marca: il menù, con la bozza dov'è il clic
        bozza_t_ = MarcaTavolo{};
        bozza_t_.rullo = rullo_t_, bozza_t_.fotogramma = foto_t_;
        punta();
        menu_t_ = true, riga_menu_t_ = 0;
        return;
    }
    strumento_col_clic();
}

// --- il disegno ---

void ScenaMissione::stampa_foto_tavolo(Tela& t, const FotoTavolo& f, Rettangolo r, bool velina) const {
    if (!f.grigi || f.grigi->empty() || f.w <= 0) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta::FOTO);
        return;
    }
    const bool neg = negativo_t_ && f.termico;
    for (int y = 0; y < r.h; ++y)
        for (int x = 0; x < r.w; ++x) {
            const int px = std::min(x * f.w / r.w, f.w - 1), py = std::min(y * f.h / r.h, f.h - 1);
            int g = (*f.grigi)[static_cast<std::size_t>(py) * static_cast<std::size_t>(f.w) + static_cast<std::size_t>(px)];
            if (neg) g = 15 - g;
            if (velina) g = 7 + g / 2;   // la carta trasparente sopra la stampa: tutto più chiaro, i segni restano
            t.pixel(r.x + x, r.y + y, static_cast<std::uint8_t>(tinta::FOTO + std::clamp(g, 0, 15)));
        }
}

void ScenaMissione::segni_tavolo(Tela& t, const FotoTavolo& f, Rettangolo r, double scala, bool velina) const {
    const auto marche = marche_tavolo();
    const DatiFkp& df = volo_->dati_fkp();
    int n = 0;
    // prima tutti i segni, poi le scritte: ognuna nel primo posto libero attorno al suo segno, più lontano con un filo (1.13.0; fino alla 1.12.0 due marche vicine si coprivano)
    struct Scritta {
        int x, y;
        std::string testo;
        std::uint8_t c;
    };
    std::vector<Scritta> scritte;
    std::vector<Rettangolo> occupati;
    for (const MarcaTavolo& m : marche) {
        if (m.rullo != f.rullo || m.fotogramma != f.indice) continue;
        if (velina && m.autore != AutoreMarca::pilota) continue;
        ++n;
        const int x = r.x + static_cast<int>(m.u * scala), y = r.y + static_cast<int>(m.v * scala);
        const std::uint8_t c = m.autore == AutoreMarca::pilota ? tinta::MATITA_ROSSA + 1 : tinta::MATITA_BLU + 1;
        // i segni: un cerchio rilevato, un quadrato riconosciuto, un triangolo identificato, una croce nel cerchio per l'esca
        if (m.tipo == TIPO_ESCA) {
            cerchio(t, x, y, 5, c);
            t.linea(x - 3, y - 3, x + 3, y + 3, c), t.linea(x - 3, y + 3, x + 3, y - 3, c);
        } else if (m.livello == LetturaFkp::rilevato) {
            cerchio(t, x, y, 4, c);
        } else if (m.livello == LetturaFkp::riconosciuto) {
            t.cornice(x - 4, y - 4, 9, 9, c);
        } else {
            t.linea(x, y - 5, x - 5, y + 4, c), t.linea(x - 5, y + 4, x + 5, y + 4, c), t.linea(x + 5, y + 4, x, y - 5, c);
        }
        if (m.quanti > 1) cerchio(t, x, y, static_cast<int>((dati_tavolo().raggio_gruppo_px + 3.0 * std::sqrt(static_cast<double>(m.quanti))) * scala), c, 2);
        std::string s = m.autore == AutoreMarca::interprete ? "И " : "";
        if (m.tipo == TIPO_ESCA) s += "ESCA";
        else if (m.livello == LetturaFkp::identificato) s += maiuscole_t(m.tipo);
        else if (m.livello == LetturaFkp::riconosciuto) {
            std::string titolo = m.classe;
            for (const ClasseFkp& k : df.classi)
                if (k.nome == m.classe) titolo = k.titolo;
            s += titolo;
        } else s += std::to_string(n);
        if (m.quanti > 1) s += " ×" + std::to_string(m.quanti);
        scritte.push_back({x, y, taglia(b7_, s, 110), c});
        occupati.push_back({x - 4, y - 4, 9, 9});
    }
    // prima i nomi, poi i numeri: i numeri si spostano meglio
    std::stable_sort(scritte.begin(), scritte.end(), [](const Scritta& a, const Scritta& b) { return a.testo.size() > 5 && b.testo.size() <= 5; });
    for (const Scritta& q : scritte) {
        const int w = b7_.misura(q.testo) + 2;
        constexpr int POSTI = 30;
        for (int k = 0; k <= POSTI; ++k) {
            const int giro = (k / 2 + 1) / 2 * ((k / 2) % 2 ? 1 : -1);   // a destra e a sinistra del segno, poi più giù e più su, una riga per volta
            Rettangolo p{k % 2 == 0 ? q.x + 6 : q.x - 6 - w, q.y - 4 + giro * 10, w, 9};
            if (k == POSTI) p = {std::clamp(q.x + 6, r.x, r.x + r.w - w), q.y - 4, w, 9};   // nessun posto libero: accanto al segno, come prima
            else if (p.x < r.x || destra(p) > destra(r) || p.y < r.y || fondo(p) > fondo(r) ||
                     std::any_of(occupati.begin(), occupati.end(), [&p](const Rettangolo& o) { return p.x < destra(o) && o.x < destra(p) && p.y < fondo(o) && o.y < fondo(p); }))
                continue;
            if (p.y != q.y - 4) t.linea(q.x, q.y + (p.y > q.y ? 5 : -5), k % 2 == 0 ? p.x : destra(p) - 1, p.y > q.y ? p.y : fondo(p) - 1, q.c);
            t.rettangolo_pieno(p.x, p.y, w, 9, velina ? tinta::FOGLIO + 15 : tinta::FOGLIO + 14);
            b7_.disegna(t, p.x + 1, p.y + 1, q.testo, q.c);
            occupati.push_back(p);
            break;
        }
    }
}

void ScenaMissione::disegna_rientro(Tela& t) {
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    switch (rientro_) {
        case Rientro::rapido: disegna_rapido(t); break;
        case Rientro::sviluppo: disegna_sviluppo(t); break;
        case Rientro::tavolo: disegna_tavolo(t); break;
        case Rientro::velina: disegna_velina(t); break;
        case Rientro::schema: disegna_schema(t); break;
        case Rientro::chiuso: break;
    }
}

void ScenaMissione::disegna_carta_muta(Tela& t, const VistaCarta& v) {
    // senza i segni delle difese e dei reparti: la verità si vede nel debriefing (C8), e il blu è della ricognizione
    const auto filtri = filtri_;
    for (const Filtro f : {F_REPARTI, F_MISSILI, F_DEPOSITI, F_RADAR, F_SAM, F_PORTATE, F_NEMICO, F_NOSTRI, F_CIVILI}) filtri_[f] = false;
    disegna_carta(t, v, false);
    filtri_ = filtri;
}

std::string ScenaMissione::testo_marca(const MarcaTavolo& m) const {
    std::string q = m.tipo == TIPO_ESCA ? "ESCA" : m.livello == LetturaFkp::identificato ? maiuscole_t(m.tipo) : m.livello == LetturaFkp::riconosciuto ? m.classe : "UN OGGETTO";
    if (m.tipo != TIPO_ESCA && m.livello == LetturaFkp::riconosciuto)
        for (const ClasseFkp& k : volo_->dati_fkp().classi)
            if (k.nome == m.classe) q = k.titolo;
    if (m.quanti > 1) q += " ×" + std::to_string(m.quanti);
    return q;
}

void ScenaMissione::disegna_rapido(Tela& t) {
    const Rettangolo& r = FOGLIO_RAPIDO;
    fogli::foglio(t, r, 12.8, fogli::Carta::macchina, 21);
    fogli::piega_orizzontale(t, r, r.y + r.h / 2);
    for (const int y : {r.y + 120, r.y + r.h - 120}) fogli::foro(t, r.x + 12, y);
    const TempiRientro tm = tempi_del_rientro();
    const DatiFkp& df = volo_->dati_fkp();
    const FascicoloBersaglio& fa = volo_->fascicolo_bersaglio();
    const std::uint64_t seme = volo_->seme_sortita();
    a14_.disegna(t, mezzo_x(r), r.y + 14, "ДОНЕСЕНИЕ ЭКИПАЖА", tinta::S_NERO, Allinea::centro);
    int y = r.y + 40;
    std::uint64_t n_riga = 0;
    const auto a_macchina = [&](const std::string& testo) {
        for (const std::string& q : a_capo_px(macchina_, testo, r.w - 60)) scrivi(t, r.x + 28, y, q, seme + ++n_riga), y += 16;
    };
    a_macchina("RAPPORTO DELL'EQUIPAGGIO DOPO L'ATTERRAGGIO");
    a_macchina("Missione «" + dm_.nome + "», № " + std::to_string(dm_.ordine) + ". Atterraggio " + ora_hhmm(tm.atterraggio_s) + ", rapporto " + ora_hhmm(tm.equipaggio_s) + ".");
    a_macchina("Dagli elenchi: che cosa si è visto, e dove. Vale come primo rapporto, con la sua ora.");
    static constexpr const char* TESTE[4] = {"BERSAGLIO", "CLASSE", "QUADRATO", "ORA"};
    const int y_teste = tavolo::campo(0, 0).y - 18, y_fine = fondo(tavolo::campo(RIGHE_RAPIDO - 1, 0)) + 6;
    t.cornice(r.x + 24, y_teste - 4, r.w - 44, y_fine - y_teste + 4, tinta::S_GRIGIO);
    t.linea_orizzontale(r.x + 24, r.x + r.w - 21, y_teste + 11, tinta::S_GRIGIO);
    b7_.disegna(t, r.x + 28, y_teste, "N.", tinta::S_GRIGIO);
    for (int k = 0; k < 4; ++k) {
        b7_.disegna(t, X_CAMPI[k], y_teste, TESTE[k], tinta::S_GRIGIO);
        t.linea_verticale(X_CAMPI[k] - 5, y_teste - 4, y_fine - 1, tinta8(tinta::FOGLIO + 8));
    }
    std::vector<RigaRapido> righe = tavolo_.rapido;
    righe.resize(RIGHE_RAPIDO);
    for (int i = 0; i < RIGHE_RAPIDO; ++i) {
        const RigaRapido& q = righe[static_cast<std::size_t>(i)];
        std::string v[4];
        v[0] = q.bersaglio == 0 ? fa.nome() : q.bersaglio == 1 ? "ALTRO OGGETTO" : "—";
        v[1] = "—";
        for (const ClasseFkp& k : df.classi)
            if (k.nome == q.classe) v[1] = k.titolo;
        v[2] = q.quadrato.empty() ? "—" : q.quadrato;
        v[3] = q.bersaglio == -1 && q.classe.empty() && q.quadrato.empty() && q.ora_s == 0.0 ? "—" : ora_hhmm(partenza_s() + q.ora_s);
        b7_.disegna(t, r.x + 28, tavolo::campo(i, 0).y + 6, std::to_string(i + 1) + ".", tinta::S_NERO);
        for (int k = 0; k < 4; ++k) {
            const Rettangolo c = tavolo::campo(i, k);
            if (i == riga_rapido_ && k == campo_rapido_) fogli::riga_scelta(t, {c.x - 3, c.y, c.w - 2, c.h});
            for (int x = c.x; x < c.x + c.w - 8; x += 2) t.pixel(x, c.y + 17, tinta::S_GRIGIO);
            // il nome intero, se serve su due righe: il bersaglio si riconosce dalla fine
            const auto pezzi = a_capo_px(macchina_, v[k], c.w - 8);
            if (pezzi.size() > 1 && k == 0) {
                b7_.disegna(t, c.x, c.y + 6, taglia(b7_, v[k], c.w - 8), tinta::S_NERO);
            } else {
                scrivi(t, c.x, c.y + 4, taglia(macchina_, v[k], c.w - 8), seme + 10 + static_cast<std::uint64_t>(i * 4 + k));
            }
        }
    }
    y = y_fine + 16, n_riga = 40;
    a_macchina("Il film arriva al laboratorio verso le " + ora_hhmm(tm.laboratorio_s) + ".");
    a_macchina("Il quadrato: la carta di lavoro, km est e nord.");
    y += 10;
    fogli::sezione(t, b7_, r.x + 28, y, r.x + r.w - 28, "COME SI COMPILA");
    y += 14;
    for (const char* q : {"FRECCE: RIGA E CAMPO · PAGSU E PAGGIÙ, O UN CLIC: IL VALORE · 1–4: IL CAMPO", "UN CLIC A SINISTRA DEL CAMPO TORNA INDIETRO, A DESTRA VA AVANTI",
                          "INVIO: CONSEGNA · 0: SALTA (IL RAPPORTO NON C'È, E IL PRIMO RAPPORTO SARÀ QUELLO COMPLETO)"})
        b7_.disegna(t, r.x + 28, y, q, tinta::S_GRIGIO), y += 12;
    fogli::bottone(t, b7_, CONSEGNA_RAPIDO, "CONSEGNA (INVIO)", tinta::MATITA_ROSSA);
    fogli::bottone(t, b7_, SALTA_RAPIDO, "SALTA (0)");

    // la cartina: i quadrati che le macchine hanno ripreso, gli stessi dell'elenco, e il conto della pellicola
    const Rettangolo& fq = tavolo::QUADRATI;
    fogli::foglio(t, fq, 14.2, fogli::Carta::liscia, 22);
    fogli::graffetta(t, fq.x + 24, fq.y - 8);
    fogli::sezione(t, b7_, fq.x + 44, fq.y + 14, fq.x + fq.w - 16, "I QUADRATI RIPRESI");
    const Rettangolo& rc = tavolo::CARTA_QUADRATI;
    const Terreno& ter = volo_->terreno();
    const auto foto = foto_del_tavolo();
    struct Quadrato {
        std::string nome;
        double x, y, da, a;
        int quanti;
    };
    std::vector<Quadrato> quadrati;
    int conta[RULLI_TAVOLO] = {};
    double x0 = 1e12, y0 = 1e12, x1 = -1e12, y1 = -1e12;
    for (const FotoTavolo& f : foto) {
        ++conta[static_cast<int>(f.rullo)];
        if (f.cielo) continue;
        x0 = std::min(x0, f.cx), x1 = std::max(x1, f.cx), y0 = std::min(y0, f.cy), y1 = std::max(y1, f.cy);
        const std::string q = quadrato_km(f.cx, f.cy);
        const auto it = std::find_if(quadrati.begin(), quadrati.end(), [&](const Quadrato& k) { return k.nome == q; });
        if (it == quadrati.end()) quadrati.push_back({q, std::floor(f.cx / 1000.0) * 1000.0, std::floor(f.cy / 1000.0) * 1000.0, f.t, f.t, 1});
        else it->da = std::min(it->da, f.t), it->a = std::max(it->a, f.t), ++it->quanti;
    }
    if (quadrati.empty()) {
        b7_.disegna(t, rc.x, rc.y + 8, "NESSUN FOTOGRAMMA SUL TERRENO", tinta::S_GRIGIO);
    } else {
        VistaCarta v(ter.ovest(), ter.sud(), ter.est(), ter.nord(), rc);
        v.adatta(x0 - 2000.0, y0 - 2000.0, x1 + 2000.0, y1 + 2000.0);
        disegna_carta_muta(t, v);
        t.imposta_ritaglio(rc);
        const std::string& scelto = righe[static_cast<std::size_t>(riga_rapido_)].quadrato;
        for (const Quadrato& q : quadrati) {
            int ax, ay, bx, by;
            v.schermo(q.x, q.y + 1000.0, ax, ay), v.schermo(q.x + 1000.0, q.y, bx, by);
            const auto c = tinta8(q.nome == scelto ? tinta::MATITA_ROSSA : tinta::MATITA_BLU + 1);
            t.cornice(ax, ay, std::max(bx - ax, 3), std::max(by - ay, 3), c);
            if (q.nome == scelto) t.cornice(ax - 1, ay - 1, std::max(bx - ax, 3) + 2, std::max(by - ay, 3) + 2, c);
            if (bx - ax >= 30) scrivi_chiaro(t, b7_, ax + 3, ay + 3, q.nome, c);
        }
        for (const FotoTavolo& f : foto) {
            if (f.cielo) continue;
            int px, py;
            v.schermo(f.cx, f.cy, px, py);
            t.linea_orizzontale(px - 1, px + 1, py, tinta::S_NERO), t.linea_verticale(px, py - 1, py + 1, tinta::S_NERO);
        }
        t.togli_ritaglio();
        t.cornice(rc.x - 1, rc.y - 1, rc.w + 2, rc.h + 2, tinta::S_NERO);
    }
    y = fondo(rc) + 8;
    b7_.disegna(t, rc.x, y, "BLU: UN QUADRATO DELL'ELENCO", tinta::S_GRIGIO), y += 10;
    b7_.disegna(t, rc.x, y, "CROCE: IL CENTRO D'UN FOTOGRAMMA", tinta::S_GRIGIO), y += 16;
    fogli::sezione(t, b7_, rc.x, y, destra(rc), "SULLA PELLICOLA"), y += 13;
    for (int k = 0; k < RULLI_TAVOLO; ++k)
        if (conta[k] > 0) b7_.disegna(t, rc.x, y, std::string(sigla_rullo(static_cast<RulloTavolo>(k))) + " · " + nome_rullo(static_cast<RulloTavolo>(k)), tinta::S_NERO), b7_.disegna(t, destra(rc), y, std::to_string(conta[k]), tinta::S_NERO, Allinea::destra), y += 11;
    y += 5;
    b7_.disegna(t, rc.x, y, "QUADRATO", tinta::S_GRIGIO), b7_.disegna(t, rc.x + 72, y, "DALLE", tinta::S_GRIGIO), b7_.disegna(t, rc.x + 140, y, "ALLE", tinta::S_GRIGIO);
    b7_.disegna(t, destra(rc), y, "FOTOGRAMMI", tinta::S_GRIGIO, Allinea::destra), y += 11;
    const int entrano = std::max((fondo(fq) - 14 - y) / 11, 1);
    for (int k = 0; k < static_cast<int>(quadrati.size()); ++k) {
        if (k == entrano - 1 && static_cast<int>(quadrati.size()) > entrano) {
            b7_.disegna(t, rc.x, y, "E ALTRI " + std::to_string(quadrati.size() - static_cast<std::size_t>(k)), tinta::S_GRIGIO);
            break;
        }
        const Quadrato& q = quadrati[static_cast<std::size_t>(k)];
        b7_.disegna(t, rc.x, y, q.nome, tinta::MATITA_BLU + 1);
        b7_.disegna(t, rc.x + 72, y, dm_.orologio(q.da), tinta::S_NERO), b7_.disegna(t, rc.x + 140, y, dm_.orologio(q.a), tinta::S_NERO);
        b7_.disegna(t, destra(rc), y, std::to_string(q.quanti), tinta::S_NERO, Allinea::destra);
        y += 11;
    }
}

void ScenaMissione::disegna_sviluppo(Tela& t) {
    const Rettangolo& fo = tavolo::SVILUPPO;
    fogli::foglio(t, fo, 12.8, fogli::Carta::macchina, 23);
    for (const int y : {fo.y + 120, fo.y + fo.h - 120}) fogli::foro(t, fo.x + 12, y);
    const TempiRientro tm = tempi_del_rientro();
    const DatiTavolo& d = dati_tavolo();
    const std::uint64_t seme = volo_->seme_sortita() + 77;
    a14_.disegna(t, mezzo_x(fo), fo.y + 14, "LO SVILUPPO DELLA PELLICOLA", tinta::S_NERO, Allinea::centro);
    int y = fo.y + 52;
    // a capo sulla larghezza della macchina da scrivere
    const auto a_macchina = [&](int x, const std::string& testo, int larghezza) {
        for (const std::string& q : a_capo_px(macchina_, testo, larghezza)) {
            scrivi(t, x, y, q, seme + 1000 + static_cast<std::uint64_t>(y - fo.y));
            y += 16;
        }
    };
    // l'orario, sulla riga del tempo: un segno a matita per ogni passo
    const int xt = fo.x + 78, y_primo = y + 6;
    int y_ultimo = y;
    const auto riga = [&](double s, const std::string& testo) {
        scrivi(t, fo.x + 28, y, ora_hhmm(s), seme + static_cast<std::uint64_t>(y - fo.y));
        y_ultimo = y + 6;
        t.rettangolo_pieno(xt - 2, y_ultimo - 2, 5, 5, tinta::MATITA_ROSSA);
        t.pixel(xt - 1, y_ultimo - 1, tinta::MATITA_ROSSA + 2);
        a_macchina(fo.x + 92, testo, fo.w - 116);
        y += 10;
    };
    riga(tm.atterraggio_s, "Atterraggio. Il film resta nella macchina.");
    riga(tm.equipaggio_s, tavolo_.rapido_fatto ? "Rapporto dell'equipaggio: consegnato, " + std::to_string(tavolo_.rapido.size()) + (tavolo_.rapido.size() == 1 ? " riga." : " righe.")
                                               : "Rapporto dell'equipaggio: saltato.");
    riga(tm.laboratorio_s, "Il film al laboratorio del reggimento: circa 1 h dopo l'atterraggio (anni '60-'70).");
    riga(tm.negativo_s, "Prime letture sul negativo bagnato: 12-15 min dopo.");
    riga(tm.tavolo_s, "Pellicola sviluppata e asciutta: " + numero(tm.sviluppo_min, 0) + " min di sviluppo (STIMA, " + numero(d.sviluppo_min[0], 0) + "-" + numero(d.sviluppo_min[1], 0) + " min).");
    for (int k = y_primo; k < y_ultimo; ++k)
        if (rumore(static_cast<std::uint64_t>(k), 3, 91) < 0.85) t.pixel(xt, k, tinta::MATITA_ROSSA + 1);
    y += 6;
    a_macchina(fo.x + 28, "Al tavolo l'orologio è fermo: è una missione singola.", fo.w - 52);
    a_macchina(fo.x + 28, "Il rapporto completo arriverà al comando alle " + ora_hhmm(tm.comando_s) + ", 1-3 h dopo il film al laboratorio.", fo.w - 52);
    y += 10;
    // che cosa c'è da leggere
    fogli::sezione(t, b7_, fo.x + 28, y, fo.x + fo.w - 28, "DA LEGGERE"), y += 14;
    const auto foto = foto_del_tavolo();
    int conta[RULLI_TAVOLO] = {};
    for (const FotoTavolo& f : foto) ++conta[static_cast<int>(f.rullo)];
    for (int k = 0; k < RULLI_TAVOLO; ++k) {
        if (conta[k] == 0) continue;
        b7_.disegna(t, fo.x + 28, y, std::string(sigla_rullo(static_cast<RulloTavolo>(k))) + " · " + nome_rullo(static_cast<RulloTavolo>(k)) + ": " + std::to_string(conta[k]) + " FOTOGRAMMI", tinta::S_NERO);
        y += 12;
    }
    if (volo_->regole().rakurs_106 && !volo_->righe_elint().empty()) b7_.disegna(t, fo.x + 28, y, "ELINT: " + std::to_string(volo_->righe_elint().size()) + " RIGHE SUL NASTRO", tinta::S_NERO), y += 12;
    b7_.disegna(t, mezzo_x(fo), fo.y + fo.h - 22, "INVIO: AL TAVOLO LUMINOSO", tinta::S_NERO, Allinea::centro);

    // La camera oscura, alla luce rossa: tre vasche sul banco e, appesa al filo, la pellicola del volo in negativo, coi suoi fotogrammi
    const Rettangolo& ca = tavolo::CAMERA_OSCURA;
    fogli::ombra(t, ca);
    if (spia_scritte) spia_scritte->posa(ca.x, ca.y, ca.w, ca.h);
    const int banco = ca.y + 372, lx = ca.x + ca.w - 72, ly = ca.y + 34;
    for (int py = ca.y; py < ca.y + ca.h; ++py)
        for (int px = ca.x; px < ca.x + ca.w; ++px) {
            const double dx = px - lx, dy = (py - ly) * 1.15, dist = std::sqrt(dx * dx + dy * dy);   // std::hypot costa dieci volte tanto, e qui sono 233 000 punti
            double v = 3.3 - dist / 120.0;
            if (py >= banco) v = 2.7 - std::abs(px - lx) / 190.0 - (py - banco) / 120.0;   // il piano del banco
            else if ((py - ca.y) % 36 == 0 || (px - ca.x + ((py - ca.y) / 36 % 2) * 26) % 52 == 0) v -= 0.8;   // le piastrelle
            t.pixel(px, py, v < 0.0 ? tinta8(blocco::NERI + (v > -0.8 && BAYER4[py & 3][px & 3] < 5 ? 1 : 0)) : fogli::sfuma(px, py, fogli::SMALTO_ROSSO, v - 0.6, 0, 3));
        }
    t.linea_orizzontale(ca.x, ca.x + ca.w - 1, banco, tinta8(fogli::SMALTO_ROSSO + 3));
    // la lampada: il vetro rosso nella sua gabbia
    for (int j = -16; j <= 16; ++j)
        for (int i = -16; i <= 16; ++i) {
            const double q = std::hypot(i, j);
            if (q > 16.0) continue;
            t.pixel(lx + i, ly + j, q > 14.0 ? tinta8(fogli::ACCIAIO + (i + j < 0 ? 5 : 2)) : (i % 6 == 0 || j % 8 == 0) && q > 3 ? tinta8(fogli::ACCIAIO + 1) : fogli::sfuma(lx + i, ly + j, fogli::SMALTO_ROSSO, 4.6 - (i + j + 10) * 0.06, 2, 4));
        }
    t.rettangolo_pieno(lx - 5, ca.y, 10, 18, tinta8(fogli::ACCIAIO + 2)), t.linea_verticale(lx - 4, ca.y, ca.y + 17, tinta8(fogli::ACCIAIO + 5));
    // il filo e le strisce: i fotogrammi veri, presi lungo tutto il volo
    const int yf = ca.y + 60, larga = 84, alto_f = 64;
    for (int px = ca.x + 6; px < ca.x + ca.w - 6; ++px) {
        const double u = static_cast<double>(px - ca.x) / ca.w;
        t.pixel(px, yf + static_cast<int>(10.0 * std::sin(u * std::numbers::pi)), tinta8(fogli::ACCIAIO + 4));
    }
    constexpr int STRISCE = 4, FOTO_STRISCIA = 4;
    const int posti = STRISCE * FOTO_STRISCIA, quanti = static_cast<int>(foto.size());
    for (int s = 0; s < STRISCE; ++s) {
        const int xs = ca.x + 22 + s * 106, ys = yf + static_cast<int>(10.0 * std::sin(static_cast<double>(xs + larga / 2 - ca.x) / ca.w * std::numbers::pi));
        const int primo = s * FOTO_STRISCIA;
        if (primo >= quanti && s > 0) break;
        const int lunga = 14 + FOTO_STRISCIA * (alto_f + 4) + (s % 2 ? 0 : 6);
        t.rettangolo_pieno(xs, ys + 4, larga, lunga, blocco::NERI);
        t.linea_verticale(xs, ys + 4, ys + 3 + lunga, tinta8(fogli::SMALTO_ROSSO + 2)), t.linea_verticale(xs + larga - 1, ys + 4, ys + 3 + lunga, blocco::NERI + 3);
        for (int k = ys + 8; k + 3 < ys + lunga; k += 7)
            for (const int px : {xs + 3, xs + larga - 6}) t.rettangolo_pieno(px, k, 3, 4, tinta8(fogli::SMALTO_ROSSO + 1));
        for (int k = 0; k < FOTO_STRISCIA; ++k) {
            const int i = quanti <= posti ? primo + k : static_cast<int>(static_cast<long>(primo + k) * (quanti - 1) / (posti - 1));
            if (i >= quanti) break;
            const FotoTavolo& f = foto[static_cast<std::size_t>(i)];
            if (!f.grigi || f.grigi->empty() || f.w <= 0) continue;
            const int w = larga - 18, h = std::min(alto_f, w * f.h / f.w), x0 = xs + 9, yy0 = ys + 12 + k * (alto_f + 4) + (alto_f - h) / 2;
            for (int j = 0; j < h; ++j)
                for (int q = 0; q < w; ++q) {
                    const int g = 15 - (*f.grigi)[static_cast<std::size_t>(j * f.h / h) * static_cast<std::size_t>(f.w) + static_cast<std::size_t>(q * f.w / w)];
                    t.pixel(x0 + q, yy0 + j, g < 3 ? tinta8(blocco::NERI) : fogli::sfuma(x0 + q, yy0 + j, fogli::SMALTO_ROSSO, (g - 3) / 12.0 * 3.4, 0, 3));
                }
        }
        // la molletta in cima e il piombo in fondo
        t.rettangolo_pieno(xs + larga / 2 - 5, ys - 6, 10, 14, tinta8(fogli::ACCIAIO + 3)), t.linea_verticale(xs + larga / 2 - 5, ys - 6, ys + 7, tinta8(fogli::ACCIAIO + 6));
        t.linea_orizzontale(xs + larga / 2 - 5, xs + larga / 2 + 4, ys + 1, tinta8(fogli::ACCIAIO + 1));
        t.rettangolo_pieno(xs + larga / 2 - 8, ys + lunga + 1, 16, 7, tinta8(fogli::ACCIAIO + 2)), t.linea_orizzontale(xs + larga / 2 - 8, xs + larga / 2 + 7, ys + lunga + 1, tinta8(fogli::ACCIAIO + 6));
    }
    // le tre vasche: rivelatore, arresto, fissaggio
    static constexpr const char* VASCHE[3] = {"ПРОЯВКА", "СТОП", "ФИКСАЖ"};
    static constexpr const char* SOTTO[3] = {"RIVELATORE", "ARRESTO", "FISSAGGIO"};
    for (int k = 0; k < 3; ++k) {
        const int x = ca.x + 20 + k * 142, yv = banco + 28, w = 128, h = 60;
        for (int j = 0; j < h; ++j) {
            const int rientro = j / 10;
            for (int i = rientro; i < w - rientro; ++i) {
                const bool orlo = j < 4 || i < rientro + 4 || i >= w - rientro - 4 || j >= h - 6;
                const double onda = std::sin((i + 20 * k) / 9.0 + std::sin(j / 5.0) * 1.6) + 0.6 * std::sin(j / 3.0 + i / 23.0);
                t.pixel(x + i, yv + j, orlo ? fogli::sfuma(x + i, yv + j, fogli::SMALTO_ROSSO, j < 4 ? 3.6 : i < w / 2 ? 2.2 : 3.0, 1, 4) : onda > 1.15 ? tinta8(fogli::SMALTO_ROSSO + 3) : fogli::sfuma(x + i, yv + j, fogli::SMALTO_ROSSO, 0.9 + 0.5 * onda, 0, 2));
            }
        }
        t.linea_orizzontale(x + 6, x + w - 7, yv + h, blocco::NERI), t.linea_orizzontale(x + 7, x + w - 8, yv + h + 1, blocco::NERI);
        b7_.disegna(t, x + w / 2, yv + h + 8, VASCHE[k], tinta8(tinta::FOGLIO + 13), Allinea::centro);
        b7_.disegna(t, x + w / 2, yv + h + 19, SOTTO[k], tinta8(fogli::SMALTO_ROSSO + 4), Allinea::centro);
    }
    t.cornice(ca.x, ca.y, ca.w, ca.h, blocco::NERI);
}

void ScenaMissione::disegna_tavolo(Tela& t) {
    ++disegni_t_;
    const auto foto = foto_del_tavolo();
    const DatiTavolo& d = dati_tavolo();
    const DatiFkp& df = volo_->dati_fkp();
    const TempiRientro tm = tempi_del_rientro();
    // le linguette dei rulli e l'ELINT
    std::vector<RulloTavolo> rulli;
    int nel_rullo = 0;
    for (const FotoTavolo& f : foto) {
        if (std::find(rulli.begin(), rulli.end(), f.rullo) == rulli.end()) rulli.push_back(f.rullo);
        if (f.rullo == rullo_t_) ++nel_rullo;
    }
    const bool elint = volo_->regole().rakurs_106 && !volo_->righe_elint().empty();
    for (int k = 0; k < static_cast<int>(rulli.size()) + (elint ? 1 : 0); ++k) {
        const bool e = k >= static_cast<int>(rulli.size());
        const bool scelto = e ? elint_t_ : !elint_t_ && rulli[static_cast<std::size_t>(k)] == rullo_t_;
        const Rettangolo r = tavolo::linguetta(k);
        if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, scelto ? tinta::FOGLIO + 15 : tinta::LEGNO + 3);
        t.linea_orizzontale(r.x, r.x + r.w - 1, r.y, scelto ? tinta::FOGLIO + 15 : tinta::LEGNO + 8), t.linea_verticale(r.x, r.y, r.y + r.h - 1, scelto ? tinta::FOGLIO + 15 : tinta::LEGNO + 7);
        b7_.disegna(t, r.x + r.w / 2, r.y + 3, e ? "ELINT" : sigla_rullo(rulli[static_cast<std::size_t>(k)]), scelto ? tinta::S_NERO : tinta::FOGLIO + 12, Allinea::centro);
    }
    const std::string testata = "TAVOLO LUMINOSO · " + ora_hhmm(tm.tavolo_s) + ", OROLOGIO FERMO";
    if (spia_scritte) spia_scritte->posa(destra(tavolo::LINGUETTE) - 300, 0, 304, 16);
    t.rettangolo_pieno(destra(tavolo::LINGUETTE) - b7_.misura(testata) - 10, 2, b7_.misura(testata) + 10, 12, tinta::LEGNO + 1);
    b7_.disegna(t, destra(tavolo::LINGUETTE) - 5, 5, testata, tinta::FOGLIO + 12, Allinea::destra);
    if (elint_t_) {
        const Rettangolo fe = in(TELA, 8, 20, 944, 512);
        fogli::foglio(t, fe, 13.0, fogli::Carta::liscia, 31);
        foto_elint(t);
        b7_.disegna(t, destra(fe) - 12, fondo(fe) - 11, "SU E GIÙ: IL RULLO · INVIO: IL RAPPORTO COMPLETO", tinta::S_GRIGIO, Allinea::destra);
        return;
    }
    vetro(t, tavolo::VETRO);
    if (nel_rullo == 0) {
        scrivi(t, TAVOLO_FOTO.x + 16, TAVOLO_FOTO.y + 20, "Niente da leggere su questo rullo.", 7);
        return;
    }
    foto_t_ = std::clamp(foto_t_, 0, nel_rullo - 1);
    std::vector<const FotoTavolo*> rullo;
    for (const FotoTavolo& f : foto)
        if (f.rullo == rullo_t_) rullo.push_back(&f);
    const FotoTavolo& f = *rullo[static_cast<std::size_t>(foto_t_)];
    // la striscia: quello scelto in mezzo, con l'annotazione a margine
    fogli::ombra(t, TAVOLO_STRISCIA, 2);
    pellicola(t, TAVOLO_STRISCIA);
    for (int k = 0; k < tavolo::STRISCIA_VISTE; ++k) {
        const int i = foto_t_ - tavolo::STRISCIA_VISTE / 2 + k;
        if (i < 0 || i >= nel_rullo) continue;
        const FotoTavolo& q = *rullo[static_cast<std::size_t>(i)];
        const int alto = 34, largo = q.h > 0 ? std::min(96, q.w * alto / q.h) : 45, h = q.h > 0 ? std::min(alto, largo * q.h / std::max(q.w, 1)) : alto;
        const int xc = TAVOLO_STRISCIA.x + 4 + k * tavolo::PASSO_STRISCIA + tavolo::PASSO_STRISCIA / 2, x = xc - largo / 2, y = TAVOLO_STRISCIA.y + 7 + (alto - h) / 2;
        stampa_foto_tavolo(t, q, {x, y, largo, h}, false);
        t.cornice(x - 1, y - 1, largo + 2, h + 2, blocco::NERI + 3);
        if (i == foto_t_) t.cornice(x - 2, y - 2, largo + 4, h + 4, tinta::MATITA_ROSSA + 1), t.cornice(x - 3, y - 3, largo + 6, h + 6, tinta::MATITA_ROSSA + 1);
        const int segnate = static_cast<int>(std::count_if(tavolo_.marche.begin(), tavolo_.marche.end(), [&](const MarcaTavolo& m) { return m.rullo == q.rullo && m.fotogramma == q.indice; }));
        for (int m = 0; m < std::min(segnate, 8); ++m) t.rettangolo_pieno(std::min(x + largo + 5, xc + 47), y + h - 3 - m * 4, 3, 3, tinta::MATITA_ROSSA + 1);   // una tacca rossa per marca
        std::string sotto = std::to_string(q.numero) + " " + dm_.orologio(q.t).substr(0, 8);
        if (tavolo_.grado_visibile) sotto += " G" + std::to_string(q.grado);   // l'assistenza dichiarata
        b7_.disegna(t, xc, TAVOLO_STRISCIA.y + TAVOLO_STRISCIA.h - 14, sotto, tinta::FOGLIO + 14, Allinea::centro);
    }
    // il fotogramma grande, coi segni; il lampo alterna il riferimento del fascicolo
    const Rettangolo rf = riquadro_foto_tavolo();
    const double s = scala_foto_tavolo();
    const FascicoloBersaglio& fa = volo_->fascicolo_bersaglio();
    const bool riferimento = lampo_t_ && fa.c_e && !fa.satellite.vuota() && (disegni_t_ / 15) % 2 == 1;
    const bool lente_su = ingr_t_ > 0 && lente_u_ >= 0.0 && f.grigi && !f.grigi->empty();
    // il punto guardato resta dov'era sul fotogramma di prima. Se in questo, più basso o più stretto, cade fuori, si guarda il centro: fuori la lente è nera
    const double lente_u = lente_u_ < f.w ? lente_u_ : f.w / 2.0, lente_v = lente_v_ < f.h ? lente_v_ : f.h / 2.0;
    // le strisce basse: il fotogramma prima e quello dopo, per seguire il terreno da uno all'altro
    for (const int verso : {-1, 1}) {
        const Rettangolo r = foto_accanto(verso);
        const int i = foto_t_ + verso;
        if (r.w == 0 || i < 0 || i >= nel_rullo) continue;
        const FotoTavolo& q = *rullo[static_cast<std::size_t>(i)];
        t.rettangolo_pieno(r.x - 2, r.y - 2, r.w + 4, r.h + 4, blocco::NERI + 1);
        stampa_foto_tavolo(t, q, r, false);
        segni_tavolo(t, q, r, s, false);
        b7_.disegna(t, r.x, verso < 0 ? r.y - 12 : r.y + r.h + 5, (verso < 0 ? "IL FOTOGRAMMA PRIMA: " : "IL FOTOGRAMMA DOPO: ") + std::to_string(q.numero) + ", " + dm_.orologio(q.t), tinta::S_GRIGIO);
    }
    t.rettangolo_pieno(rf.x - 2, rf.y - 2, rf.w + 4, rf.h + 4, blocco::NERI + 1);
    if (riferimento) {
        const int lato = std::min(rf.w, rf.h);
        for (int y = 0; y < lato; ++y)
            for (int x = 0; x < lato; ++x)
                t.pixel(rf.x + (rf.w - lato) / 2 + x, rf.y + (rf.h - lato) / 2 + y, static_cast<std::uint8_t>(tinta::FOTO + fa.satellite.stampa(x, y, lato, lato)));
        const char* q = "LAMPO: IL SATELLITE DEL FASCICOLO";
        t.rettangolo_pieno(rf.x + 2, rf.y + 2, b7_.misura(q) + 6, 11, tinta::FOGLIO + 14);
        b7_.disegna(t, rf.x + 5, rf.y + 4, q, tinta::MATITA_ROSSA + 1);
    } else {
        stampa_foto_tavolo(t, f, rf, false);
        t.imposta_ritaglio(rf);
        segni_tavolo(t, f, rf, s, false);
        if (menu_t_ && bozza_t_.rullo == f.rullo && bozza_t_.fotogramma == f.indice) {
            const int x = rf.x + static_cast<int>(bozza_t_.u * s), y = rf.y + static_cast<int>(bozza_t_.v * s);
            for (const int o : {1, 0}) {   // il bordo chiaro, poi la croce: si vede sul nero e sul bianco
                const auto c = tinta8(o ? tinta::FOGLIO + 15 : tinta::MATITA_ROSSA);
                t.linea(x - 11, y + o, x - 3, y + o, c), t.linea(x + 3, y + o, x + 11, y + o, c);
                t.linea(x + o, y - 11, x + o, y - 3, c), t.linea(x + o, y + 3, x + o, y + 11, c);
            }
        }
        if (lente_su) {   // il cerchietto dice che cosa vede la lente
            const int cx = rf.x + static_cast<int>(lente_u * s), cy = rf.y + static_cast<int>(lente_v * s), q = std::max(tavolo::RAGGIO_LENTE / ingr_t_, 3);
            cerchio(t, cx, cy, q + 1, tinta::S_NERO);
            cerchio(t, cx, cy, q, tinta::FOGLIO + 15);
        }
        t.togli_ritaglio();
    }

    // --- a destra: gli strumenti ---
    const Rettangolo& st = tavolo::STRUMENTI;
    fogli::foglio(t, st, 12.6, fogli::Carta::cartoncino, 24);
    b10_.disegna(t, st.x + 6, st.y + 4, "STRUMENTI", tinta::S_NERO);
    const auto tasto = [&](int k, const std::string& testo, bool c_e, bool acceso) {
        const Rettangolo r = tavolo::strumento(k);
        if (acceso) fogli::riga_scelta(t, r);
        // il tasto, in rilievo
        const Rettangolo q{r.x + 2, r.y + 2, 11, 11};
        t.rettangolo_pieno(q.x, q.y, q.w, q.h, tinta8(tinta::FOGLIO + (acceso ? 12 : 15)));
        t.cornice(q.x, q.y, q.w, q.h, c_e ? tinta::S_GRIGIO : tinta8(tinta::FOGLIO + 9));
        t.linea_orizzontale(q.x + 1, q.x + q.w, q.y + q.h, tinta8(tinta::FOGLIO + 8)), t.linea_verticale(q.x + q.w, q.y + 1, q.y + q.h, tinta8(tinta::FOGLIO + 8));
        b7_.disegna(t, q.x + 6, q.y + 2, std::to_string((k + 1) % 10), c_e ? tinta::S_NERO : tinta::S_GRIGIO, Allinea::centro);
        b7_.disegna(t, r.x + 18, r.y + 4, testo, c_e ? tinta::S_NERO : tinta::S_GRIGIO);
    };
    for (int k = 0; k < 4 && k < static_cast<int>(d.ingrandimenti.size()); ++k) {
        const int g = d.ingrandimenti[static_cast<std::size_t>(k)];
        tasto(k, "LENTE " + std::to_string(g) + "×" + (g == d.con_scala ? " CON LA SCALA" : ""), true, ingr_t_ == g);
    }
    tasto(4, "LAMPO COL FASCICOLO", fa.c_e, lampo_t_);
    tasto(5, "TERMICO IN NEGATIVO", f.termico, negativo_t_);
    tasto(6, "GRADO VISIBILE (ASSISTENZA)", true, tavolo_.grado_visibile);
    tasto(7, std::string("INTERPRETE (ASSISTENZA, ") + (gradino_del_volo() == Gradino::guerra_fredda ? "DI LEVA)" : "UFFICIALE)"), true, tavolo_.interprete);
    tasto(9, "IL RAPPORTO COMPLETO (INVIO)", true, false);
    b7_.disegna(t, st.x + 6, st.y + 88, "LA ROTELLA: LA LENTE", tinta::S_GRIGIO);

    // --- la lente: i punti del fotogramma più grandi, e oltre il suo dettaglio la grana (R14) ---
    const Terreno& ter = volo_->terreno();
    const auto quota = [&ter](double x, double y) { return ter.quota(x, y); };
    const Rettangolo& le = tavolo::LENTE;
    const int raggio = tavolo::RAGGIO_LENTE, cx = mezzo_x(le), cy = mezzo_y(le);
    const double mpp = lente_su ? metri_per_punto(f.camera, f.w, f.h, lente_u, lente_v, quota) : 0.0;
    fogli::foglio(t, le, 11.6, fogli::Carta::cartoncino, 25);
    for (int j = -raggio - 5; j <= raggio + 5; ++j)
        for (int i = -raggio - 5; i <= raggio + 5; ++i) {
            const double q = std::hypot(i, j);
            if (q > raggio + 5.0) continue;
            const double luce = -(i + j) / (q + 1.0);   // la ghiera brunita: la luce dall'alto a sinistra
            t.pixel(cx + i, cy + j, q <= raggio + 0.5 ? tinta8(blocco::NERI + 1) : fogli::sfuma(cx + i, cy + j, fogli::ACCIAIO, 3.4 + 2.2 * luce - (q > raggio + 4.0 || q < raggio + 1.5 ? 2.2 : 0.0), 0, 7));
        }
    if (lente_su) {
        const auto px = lente(*f.grigi, f.w, f.h, lente_u, lente_v, s, ingr_t_, raggio, sfocatura_punti(f.grd_m, f.grd_perp_m), d.grana,
                              0x7A70ull ^ (static_cast<std::uint64_t>(f.rullo) << 40) ^ static_cast<std::uint64_t>(f.indice));
        const int n = 2 * raggio + 1;
        const bool neg = negativo_t_ && f.termico;
        for (int j = 0; j < n; ++j)
            for (int i = 0; i < n; ++i) {
                const std::uint8_t g = px[static_cast<std::size_t>(j) * static_cast<std::size_t>(n) + static_cast<std::size_t>(i)];
                if (g != 255) t.pixel(cx - raggio + i, cy - raggio + j, static_cast<std::uint8_t>(tinta::FOTO + (neg ? 15 - g : g)));
            }
        if (ingr_t_ == d.con_scala && mpp > 0.0) {
            // la scala di misura: i metri d'un punto del fotogramma lì, per la lente
            const double m_px = mpp / (s * ingr_t_);
            double l = 1.0;
            for (const double q : {1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0})
                if (q / m_px <= raggio * 1.2) l = q;
            const int lp = static_cast<int>(l / m_px), y = cy + raggio / 2;
            t.rettangolo_pieno(cx - lp / 2 - 3, y - 5, lp + 7, 18, tinta8(tinta::FOGLIO + 14));
            t.linea_orizzontale(cx - lp / 2, cx - lp / 2 + lp, y, tinta::MATITA_ROSSA + 1);
            for (int k = 0; k <= 10; ++k) t.linea_verticale(cx - lp / 2 + k * lp / 10, y - (k % 5 == 0 ? 3 : 1), y, tinta::MATITA_ROSSA + 1);
            b7_.disegna(t, cx, y + 3, numero(l, 0) + " M", tinta::MATITA_ROSSA + 1, Allinea::centro);
        }
        b7_.disegna(t, le.x + 4, le.y + 4, std::to_string(ingr_t_) + "×", tinta::S_NERO);
    } else {
        b7_.disegna(t, cx, cy - 8, "LA LENTE", tinta8(tinta::FOGLIO + 12), Allinea::centro);
        b7_.disegna(t, cx, cy + 4, "TASTI 1–4 O LA ROTELLA", tinta8(tinta::FOGLIO + 8), Allinea::centro);
    }

    // --- le misure. I metri solo con la lente che ha la scala, come sul tavolo vero ---
    const Rettangolo& mi = tavolo::MISURE;
    fogli::foglio(t, mi, 14.0, fogli::Carta::quadretti, 26);
    b10_.disegna(t, mi.x + 6, mi.y + 4, "MISURE", tinta::S_NERO);
    int y = mi.y + 20;
    const auto misura = [&](const std::string& nome, const std::string& valore, int colore = tinta::S_NERO) {
        b7_.disegna(t, mi.x + 6, y, nome, tinta::S_GRIGIO);
        b7_.disegna(t, mi.x + mi.w - 6, y, valore, tinta8(colore), Allinea::destra);
        y += 13;
    };
    const bool scala_su = lente_su && ingr_t_ == d.con_scala && mpp > 0.0;
    misura("FOTOGRAMMA", std::string(sigla_rullo(f.rullo)) + " " + std::to_string(f.numero) + ", " + std::to_string(foto_t_ + 1) + " DI " + std::to_string(nel_rullo));
    misura("ORA", dm_.orologio(f.t));
    misura("QUADRATO AL CENTRO", f.cielo ? "CIELO" : quadrato_km(f.cx, f.cy));
    misura("INGRANDIMENTO", numero(s, 0) + "×" + (lente_su ? ", LENTE " + std::to_string(ingr_t_) + "×" : std::string{}));
    misura("PUNTO GUARDATO", lente_su ? numero(lente_u, 0) + ", " + numero(lente_v, 0) : "—");
    misura("UN PUNTO È", scala_su ? numero(mpp, 2) + " M" : "—");
    misura("LA LENTE VEDE", scala_su ? numero(mpp * (2 * raggio + 1) / (s * ingr_t_), 0) + " M" : "—");
    {
        // sul terreno, dall'ultima marca di questo fotogramma al punto guardato
        std::string dist = "—";
        const MarcaTavolo* ultima = nullptr;
        for (const MarcaTavolo& m : tavolo_.marche)
            if (m.rullo == f.rullo && m.fotogramma == f.indice) ultima = &m;
        if (scala_su && ultima) {
            const auto a = punto_a_terra_scatto(f.camera, f.w, f.h, ultima->u, ultima->v, quota), b = punto_a_terra_scatto(f.camera, f.w, f.h, lente_u, lente_v, quota);
            if (a && b) dist = numero(std::hypot((*a)[0] - (*b)[0], (*a)[1] - (*b)[1]), 0) + " M";
        }
        misura("DALL'ULTIMA MARCA", dist);
    }
    if (f.termico) misura("TERMICO", negativo_t_ ? "IN NEGATIVO" : "IN POSITIVO");
    if (tavolo_.grado_visibile) misura("GRADO (ASSISTENZA)", std::to_string(f.grado) + " SU 9", tinta::MATITA_BLU + 1);
    b7_.disegna(t, mi.x + 6, mi.y + mi.h - 12, "I METRI: CON LA LENTE " + std::to_string(d.con_scala) + "×", tinta::S_GRIGIO);

    // --- la marca ---
    const Rettangolo& ma = tavolo::MARCA;
    fogli::foglio(t, ma, menu_t_ ? 14.0 : 12.8, fogli::Carta::liscia, menu_t_ ? 27 : 28);
    b10_.disegna(t, ma.x + 6, ma.y + 4, "LA MARCA", tinta::S_NERO);
    if (!avviso_t_.empty()) b7_.disegna(t, ma.x + ma.w - 6, ma.y + 6, avviso_t_, tinta::MATITA_ROSSA + 1, Allinea::destra);
    if (menu_t_) {
        std::string cl = "—", tp = "—";
        const bool classe = bozza_t_.livello >= LetturaFkp::riconosciuto && bozza_t_.tipo != TIPO_ESCA, tipo = bozza_t_.livello == LetturaFkp::identificato && bozza_t_.tipo != TIPO_ESCA;
        if (classe)
            for (const ClasseFkp& k : df.classi)
                if (k.nome == bozza_t_.classe) cl = k.titolo;
        if (tipo) tp = maiuscole_t(bozza_t_.tipo);
        const auto voce = [&](int k, const std::string& testo, bool attiva) {
            const Rettangolo r = tavolo::voce_marca(k);
            if (riga_menu_t_ == k) fogli::riga_scelta(t, r);
            const auto c = tinta8(attiva ? tinta::S_NERO : tinta::S_GRIGIO);
            b7_.disegna(t, r.x + 5, r.y + 5, "<", c), b7_.disegna(t, r.x + r.w - 5, r.y + 5, ">", c, Allinea::destra);
            b7_.disegna(t, mezzo_x(r), r.y + 5, taglia(b7_, testo, r.w - 28), c, Allinea::centro);
        };
        voce(0, bozza_t_.tipo == TIPO_ESCA ? "ESCA (IDENTIFICATA COME FINTA)" : nome_livello(bozza_t_.livello), true);
        voce(1, "CLASSE: " + cl, classe);
        voce(2, "TIPO: " + tp, tipo);
        voce(3, "NUMERO: " + std::to_string(bozza_t_.quanti), true);
        fogli::bottone(t, b7_, tavolo::voce_marca(4), "SEGNA (INVIO)", tinta::MATITA_ROSSA, riga_menu_t_ == 4);
        fogli::bottone(t, b7_, tavolo::voce_marca(5), "TOGLI QUESTA", tinta::S_NERO, riga_menu_t_ == 5);
        fogli::bottone(t, b7_, tavolo::voce_marca(6), "LASCIA STARE (0)", tinta::S_NERO, riga_menu_t_ == 6);
    } else {
        y = ma.y + 22;
        for (const std::string& q : a_capo_px(b7_, "Clic sul fotogramma: una marca (rilevato, riconosciuto, identificato, col numero). Frecce: fotogramma e rullo; "
                                                   "PagSu e PagGiù: dieci; la rotella: la lente.", ma.w - 16)) {
            b7_.disegna(t, ma.x + 8, y, q, tinta::S_GRIGIO);
            y += 11;
        }
        // i quattro segni
        const auto c = tinta8(tinta::MATITA_ROSSA + 1);
        const int ys = ma.y + ma.h - 14;
        cerchio(t, ma.x + 14, ys, 4, c), b7_.disegna(t, ma.x + 24, ys - 3, "RILEVATO", tinta::S_GRIGIO);
        t.cornice(ma.x + 86, ys - 4, 9, 9, c), b7_.disegna(t, ma.x + 100, ys - 3, "RICONOSCIUTO", tinta::S_GRIGIO);
        t.linea(ma.x + 186, ys - 5, ma.x + 181, ys + 4, c), t.linea(ma.x + 181, ys + 4, ma.x + 191, ys + 4, c), t.linea(ma.x + 191, ys + 4, ma.x + 186, ys - 5, c);
        b7_.disegna(t, ma.x + 196, ys - 3, "IDENTIFICATO", tinta::S_GRIGIO);
        cerchio(t, ma.x + 278, ys, 5, c), t.linea(ma.x + 275, ys - 3, ma.x + 281, ys + 3, c), t.linea(ma.x + 275, ys + 3, ma.x + 281, ys - 3, c), b7_.disegna(t, ma.x + 288, ys - 3, "ESCA", tinta::S_GRIGIO);
    }

    // --- quel che è già segnato ---
    const Rettangolo& se = tavolo::SEGNATE;
    fogli::foglio(t, se, 13.4, fogli::Carta::macchina, 29);
    const bool piccolo = lampo_t_ && fa.c_e && !fa.satellite.vuota();   // il riferimento piccolo, fermo mentre il lampo alterna il grande
    const int largo = piccolo ? se.w - 88 : se.w - 12;
    int pilota = 0, interprete = 0;
    std::vector<MarcaTavolo> qui;
    for (const MarcaTavolo& m : marche_tavolo()) {
        (m.autore == AutoreMarca::pilota ? pilota : interprete) += 1;
        if (m.rullo == f.rullo && m.fotogramma == f.indice) qui.push_back(m);
    }
    b7_.disegna(t, se.x + 6, se.y + 5, "MARCHE: " + std::to_string(pilota) + " DEL PILOTA" + (tavolo_.interprete ? ", " + std::to_string(interprete) + " DELL'INTERPRETE" : std::string{}), tinta::S_NERO);
    std::vector<std::string> nota;
    if (menu_t_)
        nota = a_capo_px(b7_, tipi_tavolo().empty() ? "Senza fascicolo non ci sono sagome: si arriva alla classe."
                                                   : "Il tipo dalle sagome del fascicolo. Il fotogramma non impedisce di sbagliare: il giudizio arriva col punteggio.", largo);
    else if (tavolo_.interprete) {
        const bool uff = gradino_del_volo() != Gradino::guerra_fredda;
        nota = a_capo_px(b7_, std::string(uff ? "L'ufficiale interprete" : "Il soldato di leva") + " ci metterebbe " + numero(minuti_interprete(foto, d, uff), 0) +
                                  " min: qui l'orologio è fermo. Le sue marche in blu, con la И.", largo);
    }
    const int y_nota = se.y + se.h - 5 - static_cast<int>(nota.size()) * 10;
    y = y_nota;
    for (const std::string& q : nota) b7_.disegna(t, se.x + 6, y, q, menu_t_ ? tinta::S_GRIGIO : tinta::MATITA_BLU + 1), y += 10;
    const int colonne = piccolo ? 1 : 2, righe = std::max((y_nota - (se.y + 18)) / 11, 1), stanno = colonne * righe, passo = largo / colonne;
    if (qui.empty()) b7_.disegna(t, se.x + 6, se.y + 18, "SU QUESTO FOTOGRAMMA NESSUNA", tinta::S_GRIGIO);
    for (int k = 0; k < static_cast<int>(qui.size()) && k < stanno; ++k) {
        const MarcaTavolo& m = qui[static_cast<std::size_t>(k)];
        const int x = se.x + 6 + (k / righe) * passo, yy = se.y + 18 + (k % righe) * 11;
        if (k == stanno - 1 && static_cast<int>(qui.size()) > stanno) {
            b7_.disegna(t, x, yy, "E ALTRE " + std::to_string(static_cast<int>(qui.size()) - k), tinta::S_GRIGIO);
            break;
        }
        b7_.disegna(t, x, yy, taglia(b7_, std::to_string(k + 1) + ". " + (m.autore == AutoreMarca::interprete ? "И " : "") + testo_marca(m), passo - 6), m.autore == AutoreMarca::pilota ? tinta::MATITA_ROSSA + 1 : tinta::MATITA_BLU + 1);
    }
    if (piccolo) {
        const int lato = 72, x0 = se.x + se.w - lato - 4, y0 = se.y + 4;
        for (int yy = 0; yy < lato; ++yy)
            for (int xx = 0; xx < lato; ++xx) t.pixel(x0 + xx, y0 + yy, static_cast<std::uint8_t>(tinta::FOTO + fa.satellite.stampa(xx, yy, lato, lato)));
        t.cornice(x0 - 1, y0 - 1, lato + 2, lato + 2, tinta::S_NERO);
    }
}

void ScenaMissione::disegna_velina(Tela& t) {
    const Rettangolo &fo = tavolo::VELINA, &fv = tavolo::FOTO_VELINA;
    // la velina: il fotogramma marcato, sotto la carta trasparente coi segni in rosso, e l'intestazione (dossier 40 §5.2, R28)
    const auto foto = foto_del_tavolo();
    std::vector<const FotoTavolo*> marcati;
    for (const FotoTavolo& f : foto)
        if (std::any_of(tavolo_.marche.begin(), tavolo_.marche.end(), [&](const MarcaTavolo& m) { return m.rullo == f.rullo && m.fotogramma == f.indice; })) marcati.push_back(&f);
    fogli::foglio(t, fo, 14.4, fogli::Carta::liscia, 32);
    const int xl = destra(fv) + 20, x1 = destra(fo) - 16;   // la colonna della legenda
    if (marcati.empty()) {
        a14_.disegna(t, mezzo_x(fo), fo.y + 20, "ВОСКОВКА ДЕШИФРИРОВАНИЯ АЭРОСНИМКА", tinta::S_NERO, Allinea::centro);
        scrivi(t, fo.x + 20, fo.y + 70, "Nessuna marca del pilota: la velina resta bianca.", 11);
        for (int k = 0; k < 4; ++k) {   // gli angoli della stampa che non c'è
            const int x = k % 2 ? destra(fv) - 1 : fv.x, y = k / 2 ? fondo(fv) - 1 : fv.y + 40, dx = k % 2 ? -1 : 1, dy = k / 2 ? -1 : 1;
            t.linea(x, y, x + 24 * dx, y, tinta::GRAFITE + 1), t.linea(x, y, x, y + 24 * dy, tinta::GRAFITE + 1);
        }
        b7_.disegna(t, mezzo_x(fo), fo.y + fo.h - 14, "INVIO: LO SCHEMA DI RICOGNIZIONE · 0: TORNA AL TAVOLO", tinta::S_GRIGIO, Allinea::centro);
        return;
    }
    velina_t_ = std::clamp(velina_t_, 0, static_cast<int>(marcati.size()) - 1);
    const FotoTavolo& f = *marcati[static_cast<std::size_t>(velina_t_)];
    const Terreno& ter = volo_->terreno();
    const auto quota = [&ter](double x, double y) { return ter.quota(x, y); };
    double lat = 0.0, lon = 0.0;
    ter.gradi(f.cx, f.cy, lat, lon);
    const double scala = scala_fotogramma(f, quota);
    a14_.disegna(t, mezzo_x(fo), fo.y + 6, "ВОСКОВКА ДЕШИФРИРОВАНИЯ АЭРОСНИМКА " + std::to_string(dm_.ordine) + "/" + std::to_string(f.numero), tinta::S_NERO, Allinea::centro);
    b10_.disegna(t, mezzo_x(fo), fo.y + 24, "КАРТА " + foglio_50000(lat, lon) + " — МАСШТАБ " + (scala > 0.0 ? "1:" + numero(scala, 0) : std::string("—")), tinta::S_NERO, Allinea::centro);
    b7_.disegna(t, mezzo_x(fo), fo.y + 38, std::string("VELINA D'INTERPRETAZIONE DEL FOTOGRAMMA ") + std::to_string(f.numero) + " (" + sigla_rullo(f.rullo) + "), MISSIONE № " + std::to_string(dm_.ordine) +
                                ", " + dm_.orologio(f.t) + " · FOGLIO 1:50 000 · SCALA AL CENTRO",
                tinta::S_GRIGIO, Allinea::centro);
    const int s = ingrandimento_foto(f, fv), w = f.w * s, h = f.h * s;
    const Rettangolo r{fv.x + (fv.w - w) / 2, fv.y + (fv.h - h) / 2, w, h};
    if (h < fv.h - 40)   // una stampa piccola su una velina grande: gli angoli del foglio da ricalco
        for (int k = 0; k < 4; ++k) {
            const int x = k % 2 ? destra(fv) - 1 : fv.x, y = k / 2 ? fondo(fv) - 1 : fv.y, dx = k % 2 ? -1 : 1, dy = k / 2 ? -1 : 1;
            t.linea(x, y, x + 24 * dx, y, tinta::GRAFITE + 1), t.linea(x, y, x, y + 24 * dy, tinta::GRAFITE + 1);
        }
    stampa_foto_tavolo(t, f, r, true);
    // i bordi della stampa, che traspaiono, e il lato incollato della velina
    t.cornice(r.x - 1, r.y - 1, r.w + 2, r.h + 2, tinta::S_GRIGIO);
    for (int y = r.y - 1; y < r.y + r.h + 1; ++y)
        for (int x = r.x - 9; x < r.x - 3; ++x) t.pixel(x, y, fogli::sfuma(x, y, tinta::FOGLIO, 10.4 - 0.4 * ((x + y) % 5 == 0), 8, 12));
    t.imposta_ritaglio(r);
    segni_tavolo(t, f, r, s, true);
    t.togli_ritaglio();
    // la legenda: le marche di questo fotogramma, col quadrato dove cadono
    int y = fv.y, n = 0, da_dire = 0;
    fogli::sezione(t, b7_, xl, y, x1, "I SEGNI (A MATITA ROSSA)");
    y += 16;
    b7_.disegna(t, xl, y, "N.", tinta::S_GRIGIO), b7_.disegna(t, xl + 22, y, "DICHIARATO", tinta::S_GRIGIO), b7_.disegna(t, x1, y, "QUADRATO", tinta::S_GRIGIO, Allinea::destra);
    y += 12;
    const int y_segni = fondo(fv) - 44;
    for (const MarcaTavolo& m : tavolo_.marche) {
        if (m.rullo != f.rullo || m.fotogramma != f.indice) continue;
        ++n;
        if (y > y_segni - 34) {
            ++da_dire;
            continue;
        }
        b7_.disegna(t, xl, y, std::to_string(n) + ".", tinta::MATITA_ROSSA + 1);
        b7_.disegna(t, xl + 22, y, taglia(b7_, testo_marca(m), x1 - xl - 70), tinta::MATITA_ROSSA + 1);
        const auto p = punto_a_terra_scatto(f.camera, f.w, f.h, m.u, m.v, quota);
        b7_.disegna(t, x1, y, p ? quadrato_km((*p)[0], (*p)[1]) : std::string("—"), tinta::S_NERO, Allinea::destra);
        for (int x = xl; x < x1; x += 3) t.pixel(x, y + 10, tinta8(tinta::FOGLIO + 10));
        y += 14;
    }
    if (da_dire > 0) b7_.disegna(t, xl, y, "E ALTRI " + std::to_string(da_dire), tinta::S_GRIGIO);
    // la legenda dei segni, coi segni veri
    {
        const std::uint8_t c = tinta::MATITA_ROSSA + 1;
        const int a = xl + 6, b = xl + 136, y0 = y_segni + 6, y2 = y_segni + 24;
        fogli::sezione(t, b7_, xl, y_segni - 12, x1, "LEGENDA", tinta::S_GRIGIO);
        cerchio(t, a, y0, 4, c), b7_.disegna(t, a + 12, y0 - 3, "RILEVATO", tinta::S_GRIGIO);
        t.cornice(b - 4, y0 - 4, 9, 9, c), b7_.disegna(t, b + 12, y0 - 3, "RICONOSCIUTO", tinta::S_GRIGIO);
        t.linea(a, y2 - 5, a - 5, y2 + 4, c), t.linea(a - 5, y2 + 4, a + 5, y2 + 4, c), t.linea(a + 5, y2 + 4, a, y2 - 5, c);
        b7_.disegna(t, a + 12, y2 - 3, "IDENTIFICATO", tinta::S_GRIGIO);
        cerchio(t, b, y2, 5, c), t.linea(b - 3, y2 - 3, b + 3, y2 + 3, c), t.linea(b - 3, y2 + 3, b + 3, y2 - 3, c);
        b7_.disegna(t, b + 12, y2 - 3, "ESCA", tinta::S_GRIGIO);
    }
    b7_.disegna(t, mezzo_x(fo), fo.y + fo.h - 14, "SINISTRA E DESTRA: " + std::to_string(velina_t_ + 1) + " DI " + std::to_string(marcati.size()) + " · INVIO: LO SCHEMA DI RICOGNIZIONE · 0: TORNA AL TAVOLO", tinta::S_GRIGIO,
                Allinea::centro);
}

void ScenaMissione::disegna_schema(Tela& t) {
    const Rettangolo& fo = tavolo::SCHEMA;
    // lo schema di ricognizione sulla carta: i dati aerei in blu, quelli d'altre fonti (il fascicolo) in marrone (dossier 40 §5.2, R28)
    fogli::foglio(t, fo, 13.6, fogli::Carta::liscia, 33);
    const Terreno& ter = volo_->terreno();
    const FascicoloBersaglio& fa = volo_->fascicolo_bersaglio();
    const auto foto = foto_del_tavolo();
    const ValoreInformazione val = valore_informazione();
    // dove vanno i segni: l'oggetto marcato, o il punto del terreno sotto la marca
    std::vector<std::array<double, 2>> punti;
    std::vector<std::size_t> quale;
    for (std::size_t k = 0; k < val.marche.size(); ++k) {
        const MarcaTavolo& m = val.marche[k];
        if (m.autore != AutoreMarca::pilota) continue;
        const FotoTavolo* f = nullptr;
        for (const FotoTavolo& q : foto)
            if (q.rullo == m.rullo && q.indice == m.fotogramma) f = &q;
        if (!f) continue;
        const EsitoMarca& e = val.esiti[k];
        if (e.oggetto >= 0 && f->oggetti) {
            const OggettoFkp& o = (*f->oggetti)[static_cast<std::size_t>(e.oggetto)];
            punti.push_back({o.x, o.y});
        } else if (const auto p = punto_a_terra_scatto(f->camera, f->w, f->h, m.u, m.v, [&ter](double x, double y) { return ter.quota(x, y); })) {
            punti.push_back({(*p)[0], (*p)[1]});
        } else continue;
        quale.push_back(k);
    }
    double cx = fa.c_e ? fa.x : 0.0, cy = fa.c_e ? fa.y : 0.0;
    if (!fa.c_e) {
        if (!punti.empty()) cx = punti.front()[0], cy = punti.front()[1];
        else if (!foto.empty()) cx = foto.front().cx, cy = foto.front().cy;
    }
    const Rettangolo rc = tavolo::CARTA_SCHEMA;
    VistaCarta v(ter.ovest(), ter.sud(), ter.est(), ter.nord(), rc);
    v.adatta(cx - 3000.0, cy - 3000.0, cx + 3000.0, cy + 3000.0);
    // le scritte che la carta ha già messo (le sigle della rotta, i gradi): i nomi dello schema non ci vanno sopra
    SpiaScritte sulla_carta, *const di_fuori = std::exchange(spia_scritte, &sulla_carta);
    disegna_carta_muta(t, v);
    spia_scritte = di_fuori;
    if (di_fuori) di_fuori->scritte.insert(di_fuori->scritte.end(), sulla_carta.scritte.begin(), sulla_carta.scritte.end());
    t.imposta_ritaglio(rc);
    NomiSullaCarta posti;
    for (const auto& q : sulla_carta.scritte) posti.libero(q.x - 1, q.y - 1, q.w + 2, q.h + 2);
    if (fa.c_e) {
        // marrone: ciò che dice il fascicolo (coordinate scritte, la foto del satellite coi pezzi segnati)
        int px, py;
        v.schermo(fa.fx, fa.fy, px, py);
        t.linea(px - 8, py, px + 8, py, tinta::T_CURVE_FORTI), t.linea(px, py - 8, px, py + 8, tinta::T_CURVE_FORTI);
        cerchio(t, px, py, 6, tinta::T_CURVE_FORTI);
        for (const ElementoFasc& e : fa.elementi) {
            if (!e.segnato) continue;
            for (const auto& q : e.punti) {
                int ax, ay;
                v.schermo(fa.rx + q[0], fa.ry + q[1], ax, ay);
                t.rettangolo_pieno(ax - 1, ay - 1, 3, 3, tinta::T_CURVE_FORTI);
            }
        }
        const int w = b7_.misura("FASCICOLO");
        const auto p = posto_sigla(posti, px, py, w + 8, 9, std::array<std::array<int, 2>, 6>{{{9, -12}, {9, 5}, {-17 - w, -12}, {-17 - w, 5}, {-4 - w / 2, -22}, {-4 - w / 2, 13}}});
        scrivi_chiaro(t, b7_, p[0] + 4, p[1], "FASCICOLO", tinta::T_CURVE_FORTI);
    }
    // blu: i dati della ricognizione aerea, cioè le marche del pilota. Il nome solo dove c'è posto: tutti stanno nell'elenco, col numero
    for (std::size_t i = 0; i < punti.size(); ++i) {
        const MarcaTavolo& m = val.marche[quale[i]];
        int px, py;
        v.schermo(punti[i][0], punti[i][1], px, py);
        const std::uint8_t c = tinta::MATITA_BLU + 1;
        if (m.tipo == TIPO_ESCA) cerchio(t, px, py, 4, c), t.linea(px - 3, py - 3, px + 3, py + 3, c);
        else if (m.livello == LetturaFkp::rilevato) cerchio(t, px, py, 3, c);
        else if (m.livello == LetturaFkp::riconosciuto) t.cornice(px - 3, py - 3, 7, 7, c);
        else t.linea(px, py - 4, px - 4, py + 3, c), t.linea(px - 4, py + 3, px + 4, py + 3, c), t.linea(px + 4, py + 3, px, py - 4, c);
        std::string q = std::to_string(i + 1);
        if (m.livello != LetturaFkp::rilevato || m.tipo == TIPO_ESCA) q += " " + testo_marca(m);
        for (const std::string& nome : {taglia(b7_, q, 140), std::to_string(i + 1)}) {
            const int l = b7_.misura(nome);
            bool messo = false;
            for (const auto& [dx, dy] : {std::pair{7, -3}, std::pair{-7 - l, -3}, std::pair{7, 7}, std::pair{7, -13}, std::pair{-7 - l, 7}, std::pair{-7 - l, -13}})
                if (posti.libero(px + dx - 1, py + dy - 1, l + 2, 10)) {
                    scrivi_chiaro(t, b7_, px + dx, py + dy, nome, c);
                    messo = true;
                    break;
                }
            if (messo) break;
        }
    }
    t.togli_ritaglio();
    t.cornice(rc.x - 1, rc.y - 1, rc.w + 2, rc.h + 2, tinta::S_NERO);
    // a destra: la legenda, l'elenco dei segni e i tempi
    const TempiRientro tm = tempi_del_rientro();
    const int xc = destra(rc) + 20, x1 = destra(fo) - 20;
    a14_.disegna(t, (xc + x1) / 2, fo.y + 12, "РАЗВЕДСХЕМА", tinta::S_NERO, Allinea::centro);
    int y = fo.y + 40;
    const auto colonna = [&](const std::string& s, std::uint8_t c = tinta::S_NERO) {
        for (const std::string& q : a_capo_px(b7_, s, x1 - xc)) {
            b7_.disegna(t, xc, y, q, c);
            y += 11;
        }
        y += 4;
    };
    fogli::sezione(t, b7_, xc, y, x1, "SCHEMA DI RICOGNIZIONE"), y += 16;
    colonna("In blu i dati della ricognizione aerea: le marche del pilota, " + std::to_string(punti.size()) + ".", tinta::MATITA_BLU + 1);
    colonna("In marrone i dati d'altre fonti: il fascicolo (satellite, carta, agente).", tinta::T_CURVE_FORTI);
    colonna("Carta di lavoro muta, lato " + numero(rc.w * v.scala() / 1000.0, 1) + " km, nord in alto.", tinta::S_GRIGIO);
    y += 4;
    fogli::sezione(t, b7_, xc, y, x1, "I SEGNI"), y += 15;
    const int y_tempi = fo.y + fo.h - 146;
    b7_.disegna(t, xc, y, "N.", tinta::S_GRIGIO), b7_.disegna(t, xc + 24, y, "DICHIARATO", tinta::S_GRIGIO), b7_.disegna(t, xc + 250, y, "FOTOGRAMMA", tinta::S_GRIGIO), b7_.disegna(t, x1, y, "QUADRATO", tinta::S_GRIGIO, Allinea::destra);
    y += 12;
    if (punti.empty()) b7_.disegna(t, xc, y, "NESSUNO: IL PILOTA NON HA SEGNATO NIENTE", tinta::S_GRIGIO);
    for (std::size_t i = 0; i < punti.size(); ++i) {
        const MarcaTavolo& m = val.marche[quale[i]];
        if (y > y_tempi - 26 && i + 1 < punti.size()) {
            b7_.disegna(t, xc, y, "E ALTRI " + std::to_string(punti.size() - i), tinta::S_GRIGIO);
            break;
        }
        int num = 0;
        for (const FotoTavolo& q : foto)
            if (q.rullo == m.rullo && q.indice == m.fotogramma) num = q.numero;
        b7_.disegna(t, xc, y, std::to_string(i + 1) + ".", tinta::MATITA_BLU + 1), b7_.disegna(t, xc + 24, y, taglia(b7_, testo_marca(m), 216), tinta::MATITA_BLU + 1);
        b7_.disegna(t, xc + 250, y, std::string(sigla_rullo(m.rullo)) + " " + std::to_string(num), tinta::S_NERO);
        b7_.disegna(t, x1, y, quadrato_km(punti[i][0], punti[i][1]), tinta::S_NERO, Allinea::destra);
        y += 11;
    }
    y = y_tempi;
    fogli::sezione(t, b7_, xc, y, x1, "I TEMPI"), y += 16;
    colonna("Il rapporto completo (velina e schema) arriva al comando alle " + ora_hhmm(tm.comando_s) + ": 1-3 h dopo il film al laboratorio. Missione singola: basta dirlo.");
    if (!tavolo_.rapido_saltato && !tavolo_.rapido.empty()) colonna("Il rapporto rapido dell'equipaggio era già arrivato alle " + ora_hhmm(tm.equipaggio_s) + ".");
    colonna("Il foto-schema non c'è: lo si monta il giorno dopo (dossier 40 par. 5.1).", tinta::S_GRIGIO);
    b7_.disegna(t, (xc + x1) / 2, fo.y + fo.h - 14, "INVIO: CONSEGNA E AL DEBRIEFING · 0: TORNA ALLA VELINA", tinta::S_GRIGIO, Allinea::centro);
}

// --- il rullo VAL del debriefing ---

void ScenaMissione::disegna_valore(Tela& t) {
    if (eventi_d_.empty() && !missione_->eventi().empty()) debriefing_prepara();
    const int p = pagina_d_, r = rullo_d_;
    pagina_d_ = PAGINA_FOTO, rullo_d_ = rulli_foto() > RULLO_VALORE ? RULLO_VALORE : r;
    disegna_debriefing(t);
    pagina_d_ = p, rullo_d_ = r;
}

void ScenaMissione::foto_valore(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    constexpr int S = foglio_debriefing::PAGINA.x + 8;   // il margine sinistro: da qui le colonne
    if (!volo_->regole().tavolo_108) {
        // 1.13.0 (D96): la frase è più lunga d'una colonna, a capo
        int yy = fo.y + 24;
        for (const std::string& q : a_capo("Il valore dell'informazione: in questo volo il tavolo luminoso non c'era (nastro di prima della 1.4.0).", 60, 0)) scrivi(t, S, yy, q, 11 + static_cast<std::uint64_t>(yy)), yy += 14;
        return;
    }
    const ValoreInformazione v = valore_informazione();
    const DatiTavolo& d = dati_tavolo();
    const DatiFkp& df = volo_->dati_fkp();
    const TempiRientro tm = tempi_del_rientro();
    // 1.5.1: una ricognizione mostra il suo giudizio sugli EEI (nodo 109), quello che dà l'esito e il voto. Le voci del nodo 108, tutte al livello
    // «riconoscere», lì possono dare zero e non sono il suo valore
    const std::optional<GiudizioRicognizione> ric = missione_ ? missione_->giudizio_ricognizione() : std::nullopt;
    const bool eei = ric && ric->c_e;
    b7_.disegna(t, S, fo.y + 4, eei ? "IL VALORE DELL'INFORMAZIONE · DÀ L'ESITO E IL VOTO" : "IL VALORE DELL'INFORMAZIONE · FUORI DAL VOTO E DALL'ESITO", tinta::S_NERO);
    if (materiale_del_volo()) {
        const Rettangolo& at = foglio_debriefing::AL_TAVOLO;
        fogli::bottone(t, b7_, at, "0: AL TAVOLO");
    }
    b7_.disegna(t, S, fo.y + 16, "STIMA DA TARARE (DOCS/05 PAR. 8.1). NEL VOTO SOLO DALLE MISSIONI DI RICOGNIZIONE", tinta::S_GRIGIO);
    int y = fo.y + 40;
    // accanto a ogni voce, quanto ha reso sul suo peso: dal filo dello zero, blu se vale e rosso se toglie
    const auto barra = [&](int yy, double valore, double peso) {
        const int x0 = destra(fo) - 132, w = 100;
        const double parte = peso > 0.0 ? std::clamp(valore / peso, -0.2, 1.0) : 0.0;
        t.cornice(x0 - w / 5, yy, w + w / 5 + 1, 7, tinta::FOGLIO + 8);
        const int l = static_cast<int>(std::lround(parte * w));
        t.rettangolo_pieno(std::min(x0, x0 + l), yy + 1, std::abs(l), 5, valore < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::MATITA_BLU + 1);
        t.linea_verticale(x0, yy - 1, yy + 7, tinta::S_NERO);
    };
    if (eei) {
        const GiudizioRicognizione& g = *ric;
        static constexpr int X[] = {S, S + 330, S + 416, S + 472, S + 528, S + 592, S + 632, S + 680, S + 728};
        static constexpr const char* TESTE[] = {"EEI", "COMPITO", "COPERT.", "QUALITÀ", "GIUSTEZZA", "PESO", "NUOVO", "ESCHE", "VALORE"};
        for (int k = 0; k < 9; ++k) b7_.disegna(t, X[k], y, TESTE[k], tinta::S_GRIGIO);
        y += 11;
        for (const RigaEei& r : g.righe) {
            if (y > fo.y + 170) break;
            b7_.disegna(t, X[0], y, taglia(b7_, maiuscole_t(r.nome), 322), tinta::S_NERO);
            b7_.disegna(t, X[1], y, nome_compito(r.compito), tinta::S_NERO);
            b7_.disegna(t, X[2], y, numero(r.copertura, 2), tinta::S_NERO);
            b7_.disegna(t, X[3], y, numero(r.qualita, 2), tinta::S_NERO);
            b7_.disegna(t, X[4], y, numero(r.giustezza, 2, true), r.giustezza < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
            b7_.disegna(t, X[5], y, numero(r.peso, 0), tinta::S_NERO);
            b7_.disegna(t, X[6], y, r.nuovo > 1.0 ? "×" + numero(r.nuovo, 0) : "—", r.nuovo > 1.0 ? tinta::MATITA_BLU + 1 : tinta::S_GRIGIO);
            b7_.disegna(t, X[7], y, r.esche_viste > 0 ? "×" + numero(r.esche, 2) : "—", r.esche_viste > 0 ? tinta::S_NERO : tinta::S_GRIGIO);
            b7_.disegna(t, X[8], y, numero(r.valore + 0.0, 2, true), r.valore < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
            barra(y, r.valore, r.peso);
            for (const std::string& q : fogli::a_capo_punti(b7_, r.perche, destra(fo) - 12 - X[0] - 10)) b7_.disegna(t, X[0] + 10, y + 9, q, tinta::S_GRIGIO), y += 9;
            y += 11;
        }
        b7_.disegna(t, X[0], y, "ESCHE E MARCHE SENZA OGGETTO", tinta::MATITA_ROSSA + 1);
        b7_.disegna(t, X[8], y, numero(g.fuori + 0.0, 2, true), g.fuori < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        y += 12;
        t.linea_orizzontale(S, destra(fo) - 12, y, tinta::FOGLIO + 8);
        y += 4;
        b7_.disegna(t, S, y, "SOMMA " + numero(g.somma, 2, true) + " × TEMPESTIVITÀ " + numero(g.tempestivita, 2) + " × POLITICO " + numero(g.politico, 1) + " = " + numero(g.totale, 2, true) + " SU " +
                                  numero(g.pieno, 1) + ", IL " + numero(g.parte * 100.0, 0) + " %", tinta::S_NERO);
        b10_.disegna(t, destra(fo) - 12, y - 2, "VALORE " + numero(g.totale, 2, true), g.totale < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::MATITA_BLU + 1, Allinea::destra);
        y += 11;
        std::string es = maiuscole_t(nome_esito(missione_->esito()));
        b7_.disegna(t, S, y, "MISSIONE " + es + ", VOTO " + std::to_string(missione_->voto()) + " · " + nome_visti(g.visti) +
                                  (g.traccia_massima_s > 0.0 ? " · TRACCIA TENUTA " + numero(g.traccia_s, 0) + " S SU " + numero(g.traccia_massima_s, 0) + " AMMESSI" : std::string{}), tinta::S_NERO);
        y += 12;
    } else if (!v.c_e) {
        scrivi(t, S, y, "Questa missione non ha un bersaglio col suo fascicolo: le marche si giudicano, il valore non si conta.", 12);
        y += 18;
    } else {
        static constexpr int X[] = {S, S + 330, S + 388, S + 448, S + 516, S + 592, S + 632, S + 692, S + 760};
        static constexpr const char* TESTE[] = {"VOCE (EEI)", "PEZZI", "COPERT.", "QUALITÀ", "GIUSTEZZA", "PESO", "NUOVO", "VALORE", ""};
        for (int k = 0; k < 8; ++k) b7_.disegna(t, X[k], y, TESTE[k], tinta::S_GRIGIO);
        y += 11;
        const auto riga = [&](const RigaValore& r) {
            const std::string voce = r.fuori ? r.voce : maiuscole_t(r.voce);
            b7_.disegna(t, X[0], y, taglia(b7_, voce, 322), r.fuori ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
            if (!r.fuori) {
                b7_.disegna(t, X[1], y, std::to_string(r.coperti) + "/" + std::to_string(r.pezzi), tinta::S_NERO);
                b7_.disegna(t, X[2], y, numero(r.copertura, 2), tinta::S_NERO);
                b7_.disegna(t, X[3], y, numero(r.qualita, 2) + " (" + std::to_string(r.grado_migliore) + "/" + std::to_string(r.grado_richiesto) + ")", tinta::S_NERO);
            } else {
                b7_.disegna(t, X[1], y, std::to_string(r.pezzi) + " ESCHE", tinta::S_NERO);
            }
            b7_.disegna(t, X[4], y, numero(r.giustezza, 2, true), r.giustezza < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
            b7_.disegna(t, X[5], y, numero(r.peso, 0), tinta::S_NERO);
            b7_.disegna(t, X[6], y, r.nuovo > 1.0 ? "×" + numero(r.nuovo, 0) : r.smentisce ? "(SMENT.)" : "—", r.nuovo > 1.0 ? tinta::MATITA_BLU + 1 : tinta::S_GRIGIO);
            b7_.disegna(t, X[7], y, numero(r.valore, 2, true), r.valore < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
            if (!r.fuori) barra(y, r.valore, r.peso);
            y += 11;
        };
        for (const RigaValore& r : v.voci) {
            if (y > fo.y + 150) break;
            riga(r);
        }
        riga(v.fuori);
        y += 2;
        t.linea_orizzontale(S, destra(fo) - 12, y, tinta::FOGLIO + 8);
        y += 4;
        const std::string tempo = v.dal_rapido ? "DAL RAPPORTO RAPIDO DELLE " + ora_hhmm(v.ora_rapporto_s) : "DAL RAPPORTO COMPLETO DELLE " + ora_hhmm(v.ora_rapporto_s);
        b7_.disegna(t, S, y, "SOMMA " + numero(v.somma, 2, true) + " × TEMPESTIVITÀ " + numero(v.tempestivita, 2) + " × POLITICO " + numero(v.politico, 1) + " = " + numero(v.totale, 2, true), tinta::S_NERO);
        b10_.disegna(t, destra(fo) - 12, y - 2, "VALORE " + numero(v.totale, 2, true), v.totale < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::MATITA_BLU + 1, Allinea::destra);
        y += 11;
        b7_.disegna(t, S, y, "TEMPESTIVITÀ: " + tempo + ", " + numero(v.ritardo_h, 1) + " H DOPO LA PRIMA RIPRESA BUONA; DIMEZZA OGNI " + numero(v.mezza_vita_h, 0) + " H (" +
                                  (v.mezza_vita_h < 24.0 ? "MOBILE" : "FISSO") + ")", tinta::S_GRIGIO);
        y += 10;
        const Visti vi = visti_del_volo();
        const Gradino g = gradino_del_volo();
        b7_.disegna(t, S, y, std::string("POLITICO: ") + nome_visti(vi) + (g == Gradino::guerra_limitata || g == Gradino::guerra_convenzionale ? " · IN GUERRA ESSERE VISTI NON È UN FALLIMENTO POLITICO" : ""), tinta::S_GRIGIO);
        y += 10;
    }
    {
        std::string as;
        const auto voce = [&as](const std::string& q) { as += (as.empty() ? "" : ", ") + q; };
        if (tavolo_.interprete) voce(gradino_del_volo() == Gradino::guerra_fredda ? "INTERPRETE DI LEVA (DATO DEL 1962)" : "INTERPRETE UFFICIALE (DATO DEL 1962)");
        if (tavolo_.grado_visibile) voce("GRADO VISIBILE");
        if (volo_->regole().fascicolo_esatto) voce("FASCICOLO SENZA ERRORI");
        if (!volo_->regole().nome_automatico) {
        } else if (volo_->regole().fascicolo_107) voce("NOME AUTOMATICO IN VOLO");
        b7_.disegna(t, S, y, "ASSISTENZE DICHIARATE: " + (as.empty() ? std::string("NESSUNA") : as), as.empty() ? tinta::S_GRIGIO : tinta::MATITA_BLU + 1);
        y += 10;
        std::string rp = "RAPPORTO RAPIDO: ";
        if (tavolo_.rapido_saltato || tavolo_.rapido.empty()) rp += tavolo_.rapido_fatto || tavolo_.rapido_saltato ? "SALTATO" : "NON FATTO";
        else {
            int giuste = 0;
            for (const bool b : v.rapido_giusto) giuste += b;
            rp += std::to_string(tavolo_.rapido.size()) + (tavolo_.rapido.size() == 1 ? " RIGA" : " RIGHE") + " ALLE " + ora_hhmm(tm.equipaggio_s) + ", " + std::to_string(giuste) +
                  " COL BERSAGLIO, LA SUA CLASSE E IL SUO QUADRATO";
        }
        b7_.disegna(t, S, y, rp, tinta::S_GRIGIO);
        y += 12;
    }
    // le marche, una per una, accanto alla verità e al grado del fotogramma
    t.linea_orizzontale(S, destra(fo) - 12, y, tinta::FOGLIO + 8);
    y += 3;
    static constexpr int M[] = {S, S + 24, S + 48, S + 116, S + 148, S + 328, S + 428, S + 668, S + 880};
    static constexpr const char* TM[] = {"N.", "DI", "FOTOGR.", "GR.", "DICHIARATA", "SI LEGGEVA", "LA VERITÀ", "GIUDIZIO", "PUNTI"};
    for (int k = 0; k < 9; ++k) b7_.disegna(t, M[k], y, TM[k], tinta::S_GRIGIO);
    y += 10;
    if (v.marche.empty()) b7_.disegna(t, S, y, "NESSUNA MARCA: IL TAVOLO NON È STATO FATTO, O È RIMASTO VUOTO", tinta::S_NERO);
    const auto foto = foto_del_tavolo();
    const int righe_max = (fo.y + 414 - y) / 10;
    valore_riga_ = std::clamp(valore_riga_, 0, std::max(static_cast<int>(v.marche.size()) - righe_max, 0));
    for (int k = valore_riga_; k < static_cast<int>(v.marche.size()) && y <= fo.y + 404; ++k) {
        const MarcaTavolo& m = v.marche[static_cast<std::size_t>(k)];
        const EsitoMarca& e = v.esiti[static_cast<std::size_t>(k)];
        int grado = 0, numero_f = 0;
        for (const FotoTavolo& f : foto)
            if (f.rullo == m.rullo && f.indice == m.fotogramma) grado = f.grado, numero_f = f.numero;
        std::string dich = m.tipo == TIPO_ESCA ? "ESCA" : nome_livello(m.livello);
        if (m.livello == LetturaFkp::riconosciuto)
            for (const ClasseFkp& c : df.classi)
                if (c.nome == m.classe) dich += ": " + c.titolo;
        if (m.livello == LetturaFkp::identificato && m.tipo != TIPO_ESCA) dich += ": " + maiuscole_t(m.tipo);
        if (m.quanti > 1) dich += " ×" + std::to_string(m.quanti);
        const bool fuori = k < static_cast<int>(v.fuori_compito.size()) && v.fuori_compito[static_cast<std::size_t>(k)];
        const std::uint8_t c = m.autore == AutoreMarca::pilota ? tinta::S_NERO : tinta::MATITA_BLU + 1;
        b7_.disegna(t, M[0], y, std::to_string(k + 1), c);
        b7_.disegna(t, M[1], y, m.autore == AutoreMarca::pilota ? "P" : "И", c);
        b7_.disegna(t, M[2], y, std::string(sigla_rullo(m.rullo)) + " " + std::to_string(numero_f), c);
        b7_.disegna(t, M[3], y, std::to_string(grado), c);
        b7_.disegna(t, M[4], y, taglia(b7_, dich, 174), c);
        b7_.disegna(t, M[5], y, taglia(b7_, nome_livello(e.letto), 94), tinta::S_GRIGIO);
        b7_.disegna(t, M[6], y, taglia(b7_, maiuscole_t(e.verita), 234), tinta::S_GRIGIO);
        std::string giu = nome_giudizio(e.giudizio);
        if (e.oltre_il_grado) giu += ", OLTRE";
        if (fuori) giu += ", FUORI";
        b7_.disegna(t, M[7], y, taglia(b7_, giu, 206), e.punti < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        b7_.disegna(t, M[8], y, numero(e.punti, 2, true), e.punti < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        y += 10;
    }
    b7_.disegna(t, destra(fo) - 12, fo.y + 420, "SU E GIÙ: LE MARCHE · OLTRE: OLTRE IL GRADO, VALE LA METÀ · FUORI: NON È DEL BERSAGLIO", tinta::S_GRIGIO, Allinea::destra);
    (void)d;
}

}  // namespace prizrak
