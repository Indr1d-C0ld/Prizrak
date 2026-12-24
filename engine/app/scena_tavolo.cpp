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
#include <vector>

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

// le righe del pannello del tavolo e del menù della marca
using tavolo::PANNELLO_Y, tavolo::RIGA_H, tavolo::X_CAMPI, tavolo::W_CAMPI;   // dove stanno le cose: disposizioni.hpp
constexpr int RIGHE_RAPIDO = 4;
constexpr Rettangolo FOGLIO_RAPIDO = tavolo::RAPIDO, SALTA_RAPIDO = tavolo::SALTA, CONSEGNA_RAPIDO = tavolo::CONSEGNA;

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
            const double s = std::min(static_cast<double>(TAVOLO_FOTO.w) / f.w, static_cast<double>(TAVOLO_FOTO.h) / f.h);
            const int w = static_cast<int>(f.w * s), h = static_cast<int>(f.h * s);
            return {TAVOLO_FOTO.x + (TAVOLO_FOTO.w - w) / 2, TAVOLO_FOTO.y + (TAVOLO_FOTO.h - h) / 2, w, h};
        }
    return TAVOLO_FOTO;
}

double ScenaMissione::scala_foto_tavolo() const {
    for (const FotoTavolo& f : foto_del_tavolo())
        if (f.rullo == rullo_t_ && f.indice == foto_t_ && f.w > 0 && f.h > 0) return std::min(static_cast<double>(TAVOLO_FOTO.w) / f.w, static_cast<double>(TAVOLO_FOTO.h) / f.h);
    return 1.0;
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
        const Rettangolo rf = riquadro_foto_tavolo();
        if (dentro(rf, c.clic.x, c.clic.y)) {   // un altro punto: la bozza si sposta lì
            bozza_t_.u = (c.clic.x - rf.x + 0.5) / scala_foto_tavolo(), bozza_t_.v = (c.clic.y - rf.y + 0.5) / scala_foto_tavolo();
            lente_u_ = bozza_t_.u, lente_v_ = bozza_t_.v;
            return;
        }
        if (c.clic.x < TAVOLO_PANNELLO_X) return;
        const int riga = (c.clic.y - tavolo::RIGHE_Y) / RIGA_H;
        if (riga >= 0 && riga <= 3) {
            riga_menu_t_ = riga;
            cambia_menu(riga, c.clic.x < TAVOLO_PANNELLO_X + 105 ? -1 : 1);
        } else if (riga == 4) segna();
        else if (riga == 5) togli();
        else if (riga == 6) menu_t_ = false;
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
        else if (k == 9) rientro_ = Rientro::velina, velina_t_ = 0;
    };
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
        foto_t_ = std::clamp(foto_t_ + (c.clic.x - TAVOLO_STRISCIA.x) / tavolo::PASSO_STRISCIA - 2, 0, nel_rullo - 1);
        return;
    }
    const Rettangolo rf = riquadro_foto_tavolo();
    if (dentro(rf, c.clic.x, c.clic.y)) {
        // la marca: il menù, con la bozza dov'è il clic
        bozza_t_ = MarcaTavolo{};
        bozza_t_.rullo = rullo_t_, bozza_t_.fotogramma = foto_t_;
        bozza_t_.u = (c.clic.x - rf.x + 0.5) / scala_foto_tavolo(), bozza_t_.v = (c.clic.y - rf.y + 0.5) / scala_foto_tavolo();
        lente_u_ = bozza_t_.u, lente_v_ = bozza_t_.v;
        menu_t_ = true, riga_menu_t_ = 0;
        return;
    }
    if (c.clic.x >= TAVOLO_PANNELLO_X) {
        const int riga = (c.clic.y - tavolo::RIGHE_Y) / RIGA_H;
        if (riga >= 0 && riga <= 7) strumento(riga);
        else if (riga == 9) strumento(9);
    }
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
        s = taglia(b7_, s, 110);
        const int lx = std::clamp(x + 7, r.x, r.x + r.w - b7_.misura(s));
        t.rettangolo_pieno(lx - 1, y - 4, b7_.misura(s) + 2, 9, velina ? tinta::FOGLIO + 15 : tinta::FOGLIO + 14);
        b7_.disegna(t, lx, y - 3, s, c);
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

void ScenaMissione::disegna_rapido(Tela& t) {
    const Rettangolo& r = FOGLIO_RAPIDO;
    ombra_e_foglio(t, r.x, r.y, r.w, r.h, tinta::FOGLIO + 13);
    const TempiRientro tm = tempi_del_rientro();
    const DatiFkp& df = volo_->dati_fkp();
    const FascicoloBersaglio& fa = volo_->fascicolo_bersaglio();
    const std::uint64_t seme = volo_->seme_sortita();
    a14_.disegna(t, mezzo_x(r), r.y + 10, "ДОНЕСЕНИЕ ЭКИПАЖА", tinta::S_NERO, Allinea::centro);
    scrivi(t, r.x + 20, r.y + 34, "RAPPORTO DELL'EQUIPAGGIO DOPO L'ATTERRAGGIO", seme + 1);
    scrivi(t, r.x + 20, r.y + 50, "Missione «" + dm_.nome + "», № " + std::to_string(dm_.ordine) + ". Atterraggio " + ora_hhmm(tm.atterraggio_s) + ", rapporto " + ora_hhmm(tm.equipaggio_s) + ".", seme + 2);
    scrivi(t, r.x + 20, r.y + 66, "Dagli elenchi: che cosa si è visto, e dove.", seme + 3);
    scrivi(t, r.x + 20, r.y + 82, "Vale come primo rapporto, con la sua ora.", seme + 4);
    static constexpr const char* TESTE[4] = {"BERSAGLIO", "CLASSE", "QUADRATO", "ORA"};
    for (int k = 0; k < 4; ++k) b7_.disegna(t, X_CAMPI[k], r.y + 112, TESTE[k], tinta::S_GRIGIO);
    b7_.disegna(t, r.x + 16, r.y + 112, "N.", tinta::S_GRIGIO);
    std::vector<RigaRapido> righe = tavolo_.rapido;
    righe.resize(RIGHE_RAPIDO);
    for (int i = 0; i < RIGHE_RAPIDO; ++i) {
        const RigaRapido& q = righe[static_cast<std::size_t>(i)];
        const int y = tavolo::campo(i, 0).y;
        b7_.disegna(t, r.x + 18, y + 5, std::to_string(i + 1) + ".", tinta::S_NERO);
        std::string v[4];
        v[0] = q.bersaglio == 0 ? fa.nome() : q.bersaglio == 1 ? "ALTRO OGGETTO" : "—";
        v[1] = "—";
        for (const ClasseFkp& k : df.classi)
            if (k.nome == q.classe) v[1] = k.titolo;
        v[2] = q.quadrato.empty() ? "—" : q.quadrato;
        v[3] = q.bersaglio == -1 && q.classe.empty() && q.quadrato.empty() && q.ora_s == 0.0 ? "—" : ora_hhmm(partenza_s() + q.ora_s);
        for (int k = 0; k < 4; ++k) {
            const bool scelto = i == riga_rapido_ && k == campo_rapido_;
            t.linea_orizzontale(X_CAMPI[k], X_CAMPI[k] + W_CAMPI[k] - 4, y + 15, tinta::S_GRIGIO);
            if (scelto) t.cornice(X_CAMPI[k] - 2, y, W_CAMPI[k], 18, tinta::MATITA_ROSSA + 1);
            scrivi(t, X_CAMPI[k], y + 3, taglia(macchina_, v[k], W_CAMPI[k] - 8), seme + 10 + static_cast<std::uint64_t>(i * 4 + k));
        }
    }
    scrivi(t, r.x + 20, r.y + 266, "Il film arriva al laboratorio verso le " + ora_hhmm(tm.laboratorio_s) + ".", seme + 30);
    scrivi(t, r.x + 20, r.y + 282, "Il quadrato: la carta di lavoro, km est e nord.", seme + 31);
    b7_.disegna(t, r.x + 20, r.y + 316, "FRECCE: RIGA E CAMPO · PAGSU E PAGGIÙ, O UN CLIC: IL VALORE · 1–4: IL CAMPO", tinta::S_GRIGIO);
    b7_.disegna(t, r.x + 20, r.y + 328, "INVIO: CONSEGNA · 0: SALTA (IL RAPPORTO NON C'È, E IL PRIMO RAPPORTO SARÀ QUELLO COMPLETO)", tinta::S_GRIGIO);
    t.cornice(CONSEGNA_RAPIDO.x, CONSEGNA_RAPIDO.y, CONSEGNA_RAPIDO.w, CONSEGNA_RAPIDO.h, tinta::S_NERO);
    b7_.disegna(t, CONSEGNA_RAPIDO.x + CONSEGNA_RAPIDO.w / 2, CONSEGNA_RAPIDO.y + 4, "CONSEGNA (INVIO)", tinta::S_NERO, Allinea::centro);
    t.cornice(SALTA_RAPIDO.x, SALTA_RAPIDO.y, SALTA_RAPIDO.w, SALTA_RAPIDO.h, tinta::S_GRIGIO);
    b7_.disegna(t, SALTA_RAPIDO.x + SALTA_RAPIDO.w / 2, SALTA_RAPIDO.y + 4, "SALTA (0)", tinta::S_GRIGIO, Allinea::centro);
}

void ScenaMissione::disegna_sviluppo(Tela& t) {
    const Rettangolo& fo = tavolo::SVILUPPO;
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    const TempiRientro tm = tempi_del_rientro();
    const DatiTavolo& d = dati_tavolo();
    const std::uint64_t seme = volo_->seme_sortita() + 77;
    a14_.disegna(t, mezzo_x(fo), fo.y + 12, "LO SVILUPPO DELLA PELLICOLA", tinta::S_NERO, Allinea::centro);
    int y = fo.y + 44;
    // a capo sulla larghezza della macchina da scrivere
    const auto a_macchina = [&](int x, const std::string& testo, int larghezza) {
        for (const std::string& q : a_capo_px(macchina_, testo, larghezza)) {
            scrivi(t, x, y, q, seme + 1000 + static_cast<std::uint64_t>(y - TAVOLA.y));
            y += 16;
        }
    };
    const auto riga = [&](double s, const std::string& testo) {
        scrivi(t, fo.x + 20, y, ora_hhmm(s), seme + static_cast<std::uint64_t>(y - TAVOLA.y));
        a_macchina(fo.x + 76, testo, fo.w - 96);
        y += 6;
    };
    riga(tm.atterraggio_s, "Atterraggio. Il film resta nella macchina.");
    riga(tm.equipaggio_s, tavolo_.rapido_fatto ? "Rapporto dell'equipaggio: consegnato, " + std::to_string(tavolo_.rapido.size()) + (tavolo_.rapido.size() == 1 ? " riga." : " righe.")
                                               : "Rapporto dell'equipaggio: saltato.");
    riga(tm.laboratorio_s, "Il film al laboratorio del reggimento: circa 1 h dopo l'atterraggio (anni '60-'70).");
    riga(tm.negativo_s, "Prime letture sul negativo bagnato: 12-15 min dopo.");
    riga(tm.tavolo_s, "Pellicola sviluppata e asciutta: " + numero(tm.sviluppo_min, 0) + " min di sviluppo (STIMA, " + numero(d.sviluppo_min[0], 0) + "-" + numero(d.sviluppo_min[1], 0) + " min).");
    y += 8;
    a_macchina(fo.x + 20, "Al tavolo l'orologio è fermo: è una missione singola.", fo.w - 40);
    a_macchina(fo.x + 20, "Il rapporto completo arriverà al comando alle " + ora_hhmm(tm.comando_s) + ", 1-3 h dopo il film al laboratorio.", fo.w - 40);
    y += 14;
    // che cosa c'è da leggere
    int conta[RULLI_TAVOLO] = {};
    for (const FotoTavolo& f : foto_del_tavolo()) ++conta[static_cast<int>(f.rullo)];
    for (int k = 0; k < RULLI_TAVOLO; ++k) {
        if (conta[k] == 0) continue;
        b7_.disegna(t, fo.x + 20, y, std::string(sigla_rullo(static_cast<RulloTavolo>(k))) + " · " + nome_rullo(static_cast<RulloTavolo>(k)) + ": " + std::to_string(conta[k]) + " FOTOGRAMMI", tinta::S_NERO);
        y += 12;
    }
    if (volo_->regole().rakurs_106 && !volo_->righe_elint().empty()) b7_.disegna(t, fo.x + 20, y, "ELINT: " + std::to_string(volo_->righe_elint().size()) + " RIGHE SUL NASTRO", tinta::S_NERO), y += 12;
    b7_.disegna(t, mezzo_x(fo), fo.y + 380, "INVIO: AL TAVOLO LUMINOSO", tinta::S_NERO, Allinea::centro);
}

void ScenaMissione::disegna_tavolo(Tela& t) {
    const Rettangolo& fo = tavolo::VETRO;
    ++disegni_t_;
    const auto foto = foto_del_tavolo();
    const DatiTavolo& d = dati_tavolo();
    const DatiFkp& df = volo_->dati_fkp();
    const TempiRientro tm = tempi_del_rientro();
    // il vetro illuminato
    t.rettangolo_pieno(fo.x, fo.y, fo.w, fo.h, tinta::FOGLIO + 15);
    t.cornice(fo.x, fo.y, fo.w, fo.h, tinta::LEGNO + 2);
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
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, scelto ? tinta::FOGLIO + 15 : tinta::LEGNO + 3);
        b7_.disegna(t, r.x + r.w / 2, r.y + 3, e ? "ELINT" : sigla_rullo(rulli[static_cast<std::size_t>(k)]), scelto ? tinta::S_NERO : tinta::FOGLIO + 12, Allinea::centro);
    }
    b7_.disegna(t, destra(tavolo::LINGUETTE) - 6, tavolo::LINGUETTE.y + 5, "TAVOLO LUMINOSO · " + ora_hhmm(tm.tavolo_s) + ", OROLOGIO FERMO", tinta::FOGLIO + 12, Allinea::destra);
    if (elint_t_) {
        ombra_e_foglio(t, foglio_debriefing::PAGINA, tinta::FOGLIO + 13);
        foto_elint(t);
        b7_.disegna(t, destra(foglio_debriefing::PAGINA) - 8, fondo(foglio_debriefing::PAGINA) - 10, "SU E GIÙ: IL RULLO · INVIO: IL RAPPORTO COMPLETO", tinta::S_GRIGIO, Allinea::destra);
        return;
    }
    if (nel_rullo == 0) {
        scrivi(t, fo.x + 16, fo.y + 102, "Niente da leggere su questo rullo.", 7);
        return;
    }
    foto_t_ = std::clamp(foto_t_, 0, nel_rullo - 1);
    std::vector<const FotoTavolo*> rullo;
    for (const FotoTavolo& f : foto)
        if (f.rullo == rullo_t_) rullo.push_back(&f);
    const FotoTavolo& f = *rullo[static_cast<std::size_t>(foto_t_)];
    // la striscia: cinque fotogrammi, quello scelto in mezzo, con l'annotazione a margine
    t.rettangolo_pieno(TAVOLO_STRISCIA.x, TAVOLO_STRISCIA.y, TAVOLO_STRISCIA.w, TAVOLO_STRISCIA.h, blocco::NERI + 1);
    for (int x = TAVOLO_STRISCIA.x + 4; x < TAVOLO_STRISCIA.x + TAVOLO_STRISCIA.w - 6; x += 12) {
        t.rettangolo_pieno(x, TAVOLO_STRISCIA.y + 2, 6, 3, tinta::FOGLIO + 12);
        t.rettangolo_pieno(x, TAVOLO_STRISCIA.y + TAVOLO_STRISCIA.h - 5, 6, 3, tinta::FOGLIO + 12);
    }
    for (int k = 0; k < 5; ++k) {
        const int i = foto_t_ - 2 + k;
        if (i < 0 || i >= nel_rullo) continue;
        const FotoTavolo& q = *rullo[static_cast<std::size_t>(i)];
        const int alto = 44, largo = q.h > 0 ? std::min(118, q.w * alto / q.h) : 58;
        const int x = TAVOLO_STRISCIA.x + 4 + k * tavolo::PASSO_STRISCIA, y = TAVOLO_STRISCIA.y + 7;
        stampa_foto_tavolo(t, q, {x, y, largo, q.h > 0 ? std::min(alto, largo * q.h / std::max(q.w, 1)) : alto}, false);
        if (i == foto_t_) t.cornice(x - 2, y - 2, largo + 4, alto + 4, tinta::MATITA_ROSSA + 1);
        std::string sotto = std::to_string(q.numero) + " " + dm_.orologio(q.t).substr(0, 8);
        if (tavolo_.grado_visibile) sotto += " G" + std::to_string(q.grado);   // l'assistenza dichiarata
        b7_.disegna(t, x, TAVOLO_STRISCIA.y + TAVOLO_STRISCIA.h - 14, sotto, tinta::FOGLIO + 14);
    }
    // il fotogramma grande, coi segni; il lampo alterna il riferimento del fascicolo
    const Rettangolo rf = riquadro_foto_tavolo();
    const double s = scala_foto_tavolo();
    const FascicoloBersaglio& fa = volo_->fascicolo_bersaglio();
    const bool riferimento = lampo_t_ && fa.c_e && !fa.satellite.vuota() && (disegni_t_ / 15) % 2 == 1;
    t.rettangolo_pieno(rf.x - 3, rf.y - 3, rf.w + 6, rf.h + 6, blocco::NERI + 1);
    if (riferimento) {
        const int lato = std::min(rf.w, rf.h);
        for (int y = 0; y < lato; ++y)
            for (int x = 0; x < lato; ++x)
                t.pixel(rf.x + (rf.w - lato) / 2 + x, rf.y + (rf.h - lato) / 2 + y, static_cast<std::uint8_t>(tinta::FOTO + fa.satellite.stampa(x, y, lato, lato)));
        b7_.disegna(t, rf.x + 4, rf.y + 4, "LAMPO: IL SATELLITE DEL FASCICOLO", tinta::MATITA_ROSSA + 1);
    } else {
        stampa_foto_tavolo(t, f, rf, false);
        segni_tavolo(t, f, rf, s, false);
        if (menu_t_ && bozza_t_.rullo == f.rullo && bozza_t_.fotogramma == f.indice) {
            const int x = rf.x + static_cast<int>(bozza_t_.u * s), y = rf.y + static_cast<int>(bozza_t_.v * s);
            t.linea(x - 8, y, x - 3, y, tinta::MATITA_ROSSA), t.linea(x + 3, y, x + 8, y, tinta::MATITA_ROSSA);
            t.linea(x, y - 8, x, y - 3, tinta::MATITA_ROSSA), t.linea(x, y + 3, x, y + 8, tinta::MATITA_ROSSA);
        }
        // la lente: i punti del fotogramma più grandi, e oltre il suo dettaglio la grana (R14)
        if (ingr_t_ > 0 && lente_u_ >= 0.0 && f.grigi && !f.grigi->empty()) {
            const int raggio = d.raggio_px;
            const auto px = lente(*f.grigi, f.w, f.h, lente_u_, lente_v_, s, ingr_t_, raggio, sfocatura_punti(f.grd_m, f.grd_perp_m), d.grana,
                                  0x7A70ull ^ (static_cast<std::uint64_t>(f.rullo) << 40) ^ static_cast<std::uint64_t>(f.indice));
            const int cx = rf.x + static_cast<int>(lente_u_ * s), cy = rf.y + static_cast<int>(lente_v_ * s), n = 2 * raggio + 1;
            const bool neg = negativo_t_ && f.termico;
            for (int j = 0; j < n; ++j)
                for (int i = 0; i < n; ++i) {
                    const std::uint8_t g = px[static_cast<std::size_t>(j) * static_cast<std::size_t>(n) + static_cast<std::size_t>(i)];
                    if (g == 255) continue;
                    t.pixel(cx - raggio + i, cy - raggio + j, static_cast<std::uint8_t>(tinta::FOTO + (neg ? 15 - g : g)));
                }
            cerchio(t, cx, cy, raggio, tinta::S_NERO);
            cerchio(t, cx, cy, raggio + 1, tinta::LEGNO + 2);
            b7_.disegna(t, cx, cy + raggio + 4, std::to_string(ingr_t_) + "×", tinta::S_NERO, Allinea::centro);
            if (ingr_t_ == d.con_scala) {
                // la scala di misura: i metri d'un punto del fotogramma lì, per la lente
                const Terreno& ter = volo_->terreno();
                const double mpp = metri_per_punto(f.camera, f.w, f.h, lente_u_, lente_v_, [&ter](double x, double y) { return ter.quota(x, y); });
                if (mpp > 0.0) {
                    const double m_px = mpp / (s * ingr_t_);
                    double l = 1.0;
                    for (const double q : {1.0, 2.0, 5.0, 10.0, 20.0, 50.0, 100.0, 200.0, 500.0, 1000.0})
                        if (q / m_px <= raggio * 1.2) l = q;
                    const int lp = static_cast<int>(l / m_px), y = cy + raggio / 2;
                    t.linea_orizzontale(cx - lp / 2, cx - lp / 2 + lp, y, tinta::MATITA_ROSSA + 1);
                    for (int k = 0; k <= 10; ++k) t.linea_verticale(cx - lp / 2 + k * lp / 10, y - (k % 5 == 0 ? 3 : 1), y, tinta::MATITA_ROSSA + 1);
                    b7_.disegna(t, cx, y + 3, numero(l, 0) + " M", tinta::MATITA_ROSSA + 1, Allinea::centro);
                }
            }
        }
    }
    // sotto il fotogramma: il numero, l'ora, e il grado solo con l'assistenza
    {
        std::string q = std::string(sigla_rullo(f.rullo)) + " · FOTOGRAMMA " + std::to_string(f.numero) + " · " + dm_.orologio(f.t);
        if (f.termico) q += negativo_t_ ? " · TERMICO IN NEGATIVO" : " · TERMICO IN POSITIVO";
        b7_.disegna(t, fo.x + 8, fo.y + 388, q, tinta::S_NERO);
        if (tavolo_.grado_visibile)
            b7_.disegna(t, fo.x + 8, fo.y + 398, "GRADO DI LEGGIBILITÀ " + std::to_string(f.grado) + " SU 9 · ASSISTENZA DICHIARATA (DOCS/05 PAR. 12)", tinta::MATITA_BLU + 1);
        if (!avviso_t_.empty()) b7_.disegna(t, destra(fo) - 224, fo.y + 388, avviso_t_, tinta::MATITA_ROSSA + 1, Allinea::destra);
    }
    // il pannello: gli strumenti, o il menù della marca
    const int x0 = TAVOLO_PANNELLO_X;
    ombra_e_foglio(t, x0 - 4, PANNELLO_Y - 4, tavolo::PANNELLO_W - 4, 330, tinta::FOGLIO + 13);
    const auto riga = [&](int k, const std::string& testo, bool acceso, bool scelto = false) {
        const int y = tavolo::RIGHE_Y + k * RIGA_H;
        if (scelto) t.cornice(x0 - 2, y - 2, tavolo::PANNELLO_W - 8, RIGA_H - 1, tinta::MATITA_ROSSA + 1);
        b7_.disegna(t, x0, y, taglia(b7_, testo, tavolo::PANNELLO_W - 12), acceso ? tinta::S_NERO : tinta::S_GRIGIO);
    };
    if (menu_t_) {
        b10_.disegna(t, x0, PANNELLO_Y, "LA MARCA", tinta::S_NERO);
        const auto tipi = tipi_tavolo();
        std::string liv = bozza_t_.tipo == TIPO_ESCA ? "ESCA (IDENTIFICATA COME FINTA)" : nome_livello(bozza_t_.livello);
        std::string cl = "—", tp = "—";
        if (bozza_t_.livello >= LetturaFkp::riconosciuto && bozza_t_.tipo != TIPO_ESCA)
            for (const ClasseFkp& k : df.classi)
                if (k.nome == bozza_t_.classe) cl = k.titolo;
        if (bozza_t_.livello == LetturaFkp::identificato && bozza_t_.tipo != TIPO_ESCA) tp = maiuscole_t(bozza_t_.tipo);
        riga(0, "< " + liv + " >", true, riga_menu_t_ == 0);
        riga(1, "CLASSE < " + cl + " >", bozza_t_.livello >= LetturaFkp::riconosciuto && bozza_t_.tipo != TIPO_ESCA, riga_menu_t_ == 1);
        riga(2, "TIPO < " + tp + " >", bozza_t_.livello == LetturaFkp::identificato && bozza_t_.tipo != TIPO_ESCA, riga_menu_t_ == 2);
        riga(3, "NUMERO < " + std::to_string(bozza_t_.quanti) + " >", true, riga_menu_t_ == 3);
        riga(4, "SEGNA (INVIO)", true, riga_menu_t_ == 4);
        riga(5, "TOGLI LA MARCA QUI", true, riga_menu_t_ == 5);
        riga(6, "LASCIA STARE (0)", true, riga_menu_t_ == 6);
        int y = tavolo::RIGHE_Y + 8 * RIGA_H;
        for (const std::string& q : a_capo_px(b7_, tipi.empty() ? "Senza fascicolo non ci sono sagome: si arriva alla classe." :
                                                     "Il tipo dalle sagome del fascicolo. Il fotogramma non impedisce di sbagliare: il giudizio arriva col punteggio.", tavolo::PANNELLO_W - 12)) {
            b7_.disegna(t, x0, y, q, tinta::S_GRIGIO);
            y += 10;
        }
    } else {
        b10_.disegna(t, x0, PANNELLO_Y, "STRUMENTI", tinta::S_NERO);
        for (int k = 0; k < 4 && k < static_cast<int>(d.ingrandimenti.size()); ++k) {
            const int g = d.ingrandimenti[static_cast<std::size_t>(k)];
            riga(k, std::to_string(k + 1) + "  LENTE " + std::to_string(g) + "×" + (g == d.con_scala ? " CON LA SCALA" : ""), true, ingr_t_ == g);
        }
        riga(4, "5  LAMPO COL FASCICOLO", fa.c_e, lampo_t_);
        riga(5, "6  TERMICO IN NEGATIVO", f.termico, negativo_t_);
        riga(6, "7  GRADO VISIBILE (ASSISTENZA)", true, tavolo_.grado_visibile);
        riga(7, std::string("8  INTERPRETE (ASSISTENZA, ") + (gradino_del_volo() == Gradino::guerra_fredda ? "DI LEVA)" : "UFFICIALE)"), true, tavolo_.interprete);
        riga(9, "0  IL RAPPORTO COMPLETO (INVIO)", true);
        int y = tavolo::RIGHE_Y + 11 * RIGA_H;
        int pilota = 0, interprete = 0;
        for (const MarcaTavolo& m : marche_tavolo()) (m.autore == AutoreMarca::pilota ? pilota : interprete) += 1;
        b7_.disegna(t, x0, y, "MARCHE: " + std::to_string(pilota) + " DEL PILOTA" + (tavolo_.interprete ? ", " + std::to_string(interprete) + " DELL'INTERPRETE" : std::string{}), tinta::S_NERO);
        y += 14;
        for (const std::string& q : a_capo_px(b7_, "Clic sul fotogramma: una marca (rilevato, riconosciuto, identificato, col numero). Frecce: fotogramma e rullo; "
                                                   "PagSu e PagGiù: dieci; la rotella: la lente.",
                                              tavolo::PANNELLO_W - 12)) {
            b7_.disegna(t, x0, y, q, tinta::S_GRIGIO);
            y += 10;
        }
        if (tavolo_.interprete) {
            y += 4;
            const bool uff = gradino_del_volo() != Gradino::guerra_fredda;
            for (const std::string& q : a_capo_px(b7_, std::string(uff ? "L'ufficiale interprete" : "Il soldato di leva") + " ci metterebbe " +
                                                           numero(minuti_interprete(foto, d, uff), 0) + " min: qui l'orologio è fermo. Le sue marche in blu, con la И.",
                                                  tavolo::PANNELLO_W - 12)) {
                b7_.disegna(t, x0, y, q, tinta::MATITA_BLU + 1);
                y += 10;
            }
        }
        if (lampo_t_ && fa.c_e && !fa.satellite.vuota()) {
            // il riferimento piccolo nel pannello, sempre visibile mentre il lampo alterna il grande
            const int lato = 84, y_rif = fo.y + 318;
            for (int yy = 0; yy < lato; ++yy)
                for (int xx = 0; xx < lato; ++xx)
                    t.pixel(x0 + xx, y_rif + yy, static_cast<std::uint8_t>(tinta::FOTO + fa.satellite.stampa(xx, yy, lato, lato)));
            b7_.disegna(t, x0 + lato + 6, y_rif, "IL FASCICOLO:", tinta::S_GRIGIO);
            b7_.disegna(t, x0 + lato + 6, y_rif + 10, "SATELLITE", tinta::S_GRIGIO);
        }
    }
}

void ScenaMissione::disegna_velina(Tela& t) {
    const Rettangolo &fo = tavolo::VELINA, &fv = tavolo::FOTO_VELINA;
    // la velina: il fotogramma marcato, sotto la carta trasparente coi segni in rosso, e l'intestazione (dossier 40 §5.2, R28)
    const auto foto = foto_del_tavolo();
    std::vector<const FotoTavolo*> marcati;
    for (const FotoTavolo& f : foto)
        if (std::any_of(tavolo_.marche.begin(), tavolo_.marche.end(), [&](const MarcaTavolo& m) { return m.rullo == f.rullo && m.fotogramma == f.indice; })) marcati.push_back(&f);
    ombra_e_foglio(t, fo, tinta::FOGLIO + 14);
    if (marcati.empty()) {
        a14_.disegna(t, mezzo_x(fo), fo.y + 20, "ВОСКОВКА ДЕШИФРИРОВАНИЯ АЭРОСНИМКА", tinta::S_NERO, Allinea::centro);
        scrivi(t, fo.x + 20, fo.y + 70, "Nessuna marca del pilota: la velina resta bianca.", 11);
        b7_.disegna(t, mezzo_x(fo), fo.y + 420, "INVIO: LO SCHEMA DI RICOGNIZIONE · 0: TORNA AL TAVOLO", tinta::S_GRIGIO, Allinea::centro);
        return;
    }
    velina_t_ = std::clamp(velina_t_, 0, static_cast<int>(marcati.size()) - 1);
    const FotoTavolo& f = *marcati[static_cast<std::size_t>(velina_t_)];
    const Terreno& ter = volo_->terreno();
    const auto quota = [&ter](double x, double y) { return ter.quota(x, y); };
    double lat = 0.0, lon = 0.0;
    ter.gradi(f.cx, f.cy, lat, lon);
    const double scala = scala_fotogramma(f, quota);
    a14_.disegna(t, mezzo_x(fo), fo.y + 10, "ВОСКОВКА ДЕШИФРИРОВАНИЯ АЭРОСНИМКА " + std::to_string(dm_.ordine) + "/" + std::to_string(f.numero), tinta::S_NERO, Allinea::centro);
    b10_.disegna(t, mezzo_x(fo), fo.y + 30, "КАРТА " + foglio_50000(lat, lon) + " — МАСШТАБ " + (scala > 0.0 ? "1:" + numero(scala, 0) : std::string("—")), tinta::S_NERO, Allinea::centro);
    b7_.disegna(t, mezzo_x(fo), fo.y + 44, std::string("VELINA D'INTERPRETAZIONE DEL FOTOGRAMMA ") + std::to_string(f.numero) + " (" + sigla_rullo(f.rullo) + "), MISSIONE № " + std::to_string(dm_.ordine) +
                                ", " + dm_.orologio(f.t) + " · FOGLIO 1:50 000 · SCALA AL CENTRO",
                tinta::S_GRIGIO, Allinea::centro);
    const double s = std::min(static_cast<double>(fv.w) / std::max(f.w, 1), static_cast<double>(fv.h) / std::max(f.h, 1));
    const int w = static_cast<int>(f.w * s), h = static_cast<int>(f.h * s);
    const Rettangolo r{fv.x, fv.y + (fv.h - h) / 2, w, h};
    stampa_foto_tavolo(t, f, r, true);
    t.cornice(r.x - 1, r.y - 1, r.w + 2, r.h + 2, tinta::S_GRIGIO);
    // il lato incollato della velina e i contorni per orientarla
    t.rettangolo_pieno(r.x - 6, r.y - 1, 4, r.h + 2, tinta::FOGLIO + 10);
    segni_tavolo(t, f, r, s, true);
    // la legenda: le marche di questo fotogramma
    int y = fo.y + 70, n = 0;
    b7_.disegna(t, fo.x + 432, fo.y + 60, "I SEGNI (A MATITA ROSSA)", tinta::S_NERO);
    const DatiFkp& df = volo_->dati_fkp();
    for (const MarcaTavolo& m : tavolo_.marche) {
        if (m.rullo != f.rullo || m.fotogramma != f.indice) continue;
        std::string q = std::to_string(++n) + ". ";
        if (m.tipo == TIPO_ESCA) q += "ESCA";
        else if (m.livello == LetturaFkp::identificato) q += maiuscole_t(m.tipo);
        else if (m.livello == LetturaFkp::riconosciuto) {
            for (const ClasseFkp& k : df.classi)
                if (k.nome == m.classe) q += k.titolo;
        } else q += "UN OGGETTO";
        if (m.quanti > 1) q += " ×" + std::to_string(m.quanti);
        b7_.disegna(t, fo.x + 432, y, taglia(b7_, q, 160), tinta::MATITA_ROSSA + 1);
        y += 11;
        if (y > fo.y + 380) break;
    }
    // la legenda dei segni, coi segni veri
    {
        const std::uint8_t c = tinta::MATITA_ROSSA + 1;
        cerchio(t, fo.x + 436, fo.y + 384, 4, c);
        b7_.disegna(t, fo.x + 444, fo.y + 381, "RILEVATO", tinta::S_GRIGIO);
        t.cornice(fo.x + 512, fo.y + 380, 9, 9, c);
        b7_.disegna(t, fo.x + 524, fo.y + 381, "RICONOSCIUTO", tinta::S_GRIGIO);
        t.linea(fo.x + 436, fo.y + 393, fo.x + 431, fo.y + 402, c), t.linea(fo.x + 431, fo.y + 402, fo.x + 441, fo.y + 402, c), t.linea(fo.x + 441, fo.y + 402, fo.x + 436, fo.y + 393, c);
        b7_.disegna(t, fo.x + 444, fo.y + 396, "IDENTIFICATO", tinta::S_GRIGIO);
        cerchio(t, fo.x + 516, fo.y + 398, 5, c), t.linea(fo.x + 513, fo.y + 395, fo.x + 519, fo.y + 401, c), t.linea(fo.x + 513, fo.y + 401, fo.x + 519, fo.y + 395, c);
        b7_.disegna(t, fo.x + 524, fo.y + 396, "ESCA", tinta::S_GRIGIO);
    }
    b7_.disegna(t, mezzo_x(fo), fo.y + 424, "SINISTRA E DESTRA: " + std::to_string(velina_t_ + 1) + " DI " + std::to_string(marcati.size()) + " · INVIO: LO SCHEMA DI RICOGNIZIONE · 0: TORNA AL TAVOLO", tinta::S_GRIGIO,
                Allinea::centro);
}

void ScenaMissione::disegna_schema(Tela& t) {
    const Rettangolo& fo = tavolo::SCHEMA;
    // lo schema di ricognizione sulla carta: i dati aerei in blu, quelli d'altre fonti (il fascicolo) in marrone (dossier 40 §5.2, R28)
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    a14_.disegna(t, fo.x + 518, fo.y + 6, "РАЗВЕДСХЕМА", tinta::S_NERO, Allinea::centro);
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
    {
        // la carta muta di riferimento: senza i segni delle difese e dei reparti, che hanno il blu della ricognizione
        const auto filtri = filtri_;
        for (const Filtro f : {F_REPARTI, F_MISSILI, F_DEPOSITI, F_RADAR, F_SAM, F_PORTATE, F_NEMICO, F_NOSTRI, F_CIVILI}) filtri_[f] = false;
        disegna_carta(t, v, false);
        filtri_ = filtri;
    }
    t.imposta_ritaglio(rc);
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
        b7_.disegna(t, px + 9, py - 12, "FASCICOLO", tinta::T_CURVE_FORTI);
    }
    // blu: i dati della ricognizione aerea, cioè le marche del pilota
    const DatiFkp& df = volo_->dati_fkp();
    for (std::size_t i = 0; i < punti.size(); ++i) {
        const MarcaTavolo& m = val.marche[quale[i]];
        int px, py;
        v.schermo(punti[i][0], punti[i][1], px, py);
        const std::uint8_t c = tinta::MATITA_BLU + 1;
        if (m.tipo == TIPO_ESCA) cerchio(t, px, py, 4, c), t.linea(px - 3, py - 3, px + 3, py + 3, c);
        else if (m.livello == LetturaFkp::rilevato) cerchio(t, px, py, 3, c);
        else if (m.livello == LetturaFkp::riconosciuto) t.cornice(px - 3, py - 3, 7, 7, c);
        else t.linea(px, py - 4, px - 4, py + 3, c), t.linea(px - 4, py + 3, px + 4, py + 3, c), t.linea(px + 4, py + 3, px, py - 4, c);
        std::string q = m.tipo == TIPO_ESCA ? "ESCA" : m.livello == LetturaFkp::identificato ? maiuscole_t(m.tipo) : m.livello == LetturaFkp::riconosciuto ? m.classe : "";
        if (m.livello == LetturaFkp::riconosciuto)
            for (const ClasseFkp& k : df.classi)
                if (k.nome == m.classe) q = k.titolo;
        if (m.quanti > 1) q += " ×" + std::to_string(m.quanti);
        if (!q.empty()) b7_.disegna(t, px + 6, py - 3, taglia(b7_, q, 90), c);
    }
    t.togli_ritaglio();
    t.cornice(rc.x - 1, rc.y - 1, rc.w + 2, rc.h + 2, tinta::S_NERO);
    // a destra: la legenda e i tempi
    const TempiRientro tm = tempi_del_rientro();
    int y = fo.y + 30;
    const auto colonna = [&](const std::string& s, std::uint8_t c = tinta::S_NERO) {
        for (const std::string& q : a_capo_px(b7_, s, 196)) {
            b7_.disegna(t, fo.x + 420, y, q, c);
            y += 10;
        }
        y += 4;
    };
    colonna("SCHEMA DI RICOGNIZIONE", tinta::S_NERO);
    colonna("In blu i dati della ricognizione aerea: le marche del pilota, " + std::to_string(punti.size()) + ".", tinta::MATITA_BLU + 1);
    colonna("In marrone i dati d'altre fonti: il fascicolo (satellite, carta, agente).", tinta::T_CURVE_FORTI);
    colonna("Carta di lavoro muta, lato " + numero(rc.w * v.scala() / 1000.0, 1) + " km, nord in alto.", tinta::S_GRIGIO);
    colonna("Il rapporto completo (velina e schema) arriva al comando alle " + ora_hhmm(tm.comando_s) + ": 1-3 h dopo il film al laboratorio. Missione singola: basta dirlo.");
    if (!tavolo_.rapido_saltato && !tavolo_.rapido.empty()) colonna("Il rapporto rapido dell'equipaggio era già arrivato alle " + ora_hhmm(tm.equipaggio_s) + ".");
    colonna("Il foto-schema non c'è: lo si monta il giorno dopo (dossier 40 par. 5.1).", tinta::S_GRIGIO);
    b7_.disegna(t, mezzo_x(fo), fo.y + 430, "INVIO: CONSEGNA E AL DEBRIEFING · 0: TORNA ALLA VELINA", tinta::S_GRIGIO, Allinea::centro);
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
    constexpr int S = foglio_debriefing::PAGINA.x + 6;   // il margine sinistro: da qui le colonne
    if (!volo_->regole().tavolo_108) {
        scrivi(t, fo.x + 6, fo.y + 22, "Il valore dell'informazione: in questo volo il tavolo luminoso non c'era (nastro di prima della 1.4.0).", 11);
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
    b7_.disegna(t, fo.x + 6, fo.y + 4, eei ? "IL VALORE DELL'INFORMAZIONE · DÀ L'ESITO E IL VOTO" : "IL VALORE DELL'INFORMAZIONE · FUORI DAL VOTO E DALL'ESITO", tinta::S_NERO);
    if (materiale_del_volo()) {
        const Rettangolo& at = foglio_debriefing::AL_TAVOLO;
        t.cornice(at.x, at.y, at.w, at.h, tinta::S_NERO);
        b7_.disegna(t, at.x + at.w / 2, at.y + 2, "0: AL TAVOLO", tinta::S_NERO, Allinea::centro);
    }
    b7_.disegna(t, fo.x + 6, fo.y + 16, "STIMA DA TARARE (DOCS/05 PAR. 8.1). NEL VOTO SOLO DALLE MISSIONI DI RICOGNIZIONE", tinta::S_GRIGIO);
    int y = fo.y + 32;
    if (eei) {
        const GiudizioRicognizione& g = *ric;
        static constexpr int X[] = {S, S + 210, S + 278, S + 324, S + 370, S + 424, S + 456, S + 500, S + 548};
        static constexpr const char* TESTE[] = {"EEI", "COMPITO", "COPERT.", "QUALITÀ", "GIUSTEZZA", "PESO", "NUOVO", "ESCHE", "VALORE"};
        for (int k = 0; k < 9; ++k) b7_.disegna(t, X[k], y, TESTE[k], tinta::S_GRIGIO);
        y += 11;
        for (const RigaEei& r : g.righe) {
            if (y > fo.y + 138) break;
            b7_.disegna(t, X[0], y, taglia(b7_, maiuscole_t(r.nome), 208), tinta::S_NERO);
            b7_.disegna(t, X[1], y, nome_compito(r.compito), tinta::S_NERO);
            b7_.disegna(t, X[2], y, numero(r.copertura, 2), tinta::S_NERO);
            b7_.disegna(t, X[3], y, numero(r.qualita, 2), tinta::S_NERO);
            b7_.disegna(t, X[4], y, numero(r.giustezza, 2, true), r.giustezza < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
            b7_.disegna(t, X[5], y, numero(r.peso, 0), tinta::S_NERO);
            b7_.disegna(t, X[6], y, r.nuovo > 1.0 ? "×" + numero(r.nuovo, 0) : "—", r.nuovo > 1.0 ? tinta::MATITA_BLU + 1 : tinta::S_GRIGIO);
            b7_.disegna(t, X[7], y, r.esche_viste > 0 ? "×" + numero(r.esche, 2) : "—", r.esche_viste > 0 ? tinta::S_NERO : tinta::S_GRIGIO);
            b7_.disegna(t, X[8], y, numero(r.valore + 0.0, 2, true), r.valore < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
            b7_.disegna(t, X[0] + 10, y + 9, r.perche, tinta::S_GRIGIO);
            y += 19;
        }
        b7_.disegna(t, X[0], y, "ESCHE E MARCHE SENZA OGGETTO", tinta::MATITA_ROSSA + 1);
        b7_.disegna(t, X[8], y, numero(g.fuori + 0.0, 2, true), g.fuori < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        y += 12;
        t.linea_orizzontale(fo.x + 6, fo.x + 620, y, tinta::FOGLIO + 8);
        y += 4;
        b7_.disegna(t, fo.x + 6, y, "SOMMA " + numero(g.somma, 2, true) + " × TEMPESTIVITÀ " + numero(g.tempestivita, 2) + " × POLITICO " + numero(g.politico, 1) + " = " + numero(g.totale, 2, true) + " SU " +
                                  numero(g.pieno, 1) + ", IL " + numero(g.parte * 100.0, 0) + " %", tinta::S_NERO);
        b10_.disegna(t, destra(fo) - 8, y - 2, "VALORE " + numero(g.totale, 2, true), g.totale < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::MATITA_BLU + 1, Allinea::destra);
        y += 11;
        std::string es = maiuscole_t(nome_esito(missione_->esito()));
        b7_.disegna(t, fo.x + 6, y, "MISSIONE " + es + ", VOTO " + std::to_string(missione_->voto()) + " · " + nome_visti(g.visti) +
                                  (g.traccia_massima_s > 0.0 ? " · TRACCIA TENUTA " + numero(g.traccia_s, 0) + " S SU " + numero(g.traccia_massima_s, 0) + " AMMESSI" : std::string{}), tinta::S_NERO);
        y += 12;
    } else if (!v.c_e) {
        scrivi(t, fo.x + 6, y, "Questa missione non ha un bersaglio col suo fascicolo: le marche si giudicano, il valore non si conta.", 12);
        y += 18;
    } else {
        static constexpr int X[] = {S, S + 188, S + 234, S + 288, S + 344, S + 410, S + 458, S + 504, S + 560};
        static constexpr const char* TESTE[] = {"VOCE (EEI)", "PEZZI", "COPERT.", "QUALITÀ", "GIUSTEZZA", "PESO", "NUOVO", "VALORE", ""};
        for (int k = 0; k < 8; ++k) b7_.disegna(t, X[k], y, TESTE[k], tinta::S_GRIGIO);
        y += 11;
        const auto riga = [&](const RigaValore& r) {
            const std::string voce = r.fuori ? r.voce : maiuscole_t(r.voce);
            b7_.disegna(t, X[0], y, taglia(b7_, voce, 184), r.fuori ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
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
            y += 10;
        };
        for (const RigaValore& r : v.voci) {
            if (y > fo.y + 128) break;
            riga(r);
        }
        riga(v.fuori);
        y += 2;
        t.linea_orizzontale(fo.x + 6, fo.x + 620, y, tinta::FOGLIO + 8);
        y += 4;
        const std::string tempo = v.dal_rapido ? "DAL RAPPORTO RAPIDO DELLE " + ora_hhmm(v.ora_rapporto_s) : "DAL RAPPORTO COMPLETO DELLE " + ora_hhmm(v.ora_rapporto_s);
        b7_.disegna(t, fo.x + 6, y, "SOMMA " + numero(v.somma, 2, true) + " × TEMPESTIVITÀ " + numero(v.tempestivita, 2) + " × POLITICO " + numero(v.politico, 1) + " = " + numero(v.totale, 2, true), tinta::S_NERO);
        b10_.disegna(t, destra(fo) - 8, y - 2, "VALORE " + numero(v.totale, 2, true), v.totale < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::MATITA_BLU + 1, Allinea::destra);
        y += 11;
        b7_.disegna(t, fo.x + 6, y, "TEMPESTIVITÀ: " + tempo + ", " + numero(v.ritardo_h, 1) + " H DOPO LA PRIMA RIPRESA BUONA; DIMEZZA OGNI " + numero(v.mezza_vita_h, 0) + " H (" +
                                  (v.mezza_vita_h < 24.0 ? "MOBILE" : "FISSO") + ")", tinta::S_GRIGIO);
        y += 10;
        const Visti vi = visti_del_volo();
        const Gradino g = gradino_del_volo();
        b7_.disegna(t, fo.x + 6, y, std::string("POLITICO: ") + nome_visti(vi) + (g == Gradino::guerra_limitata || g == Gradino::guerra_convenzionale ? " · IN GUERRA ESSERE VISTI NON È UN FALLIMENTO POLITICO" : ""), tinta::S_GRIGIO);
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
        b7_.disegna(t, fo.x + 6, y, "ASSISTENZE DICHIARATE: " + (as.empty() ? std::string("NESSUNA") : as), as.empty() ? tinta::S_GRIGIO : tinta::MATITA_BLU + 1);
        y += 10;
        std::string rp = "RAPPORTO RAPIDO: ";
        if (tavolo_.rapido_saltato || tavolo_.rapido.empty()) rp += tavolo_.rapido_fatto || tavolo_.rapido_saltato ? "SALTATO" : "NON FATTO";
        else {
            int giuste = 0;
            for (const bool b : v.rapido_giusto) giuste += b;
            rp += std::to_string(tavolo_.rapido.size()) + (tavolo_.rapido.size() == 1 ? " RIGA" : " RIGHE") + " ALLE " + ora_hhmm(tm.equipaggio_s) + ", " + std::to_string(giuste) +
                  " COL BERSAGLIO, LA SUA CLASSE E IL SUO QUADRATO";
        }
        b7_.disegna(t, fo.x + 6, y, rp, tinta::S_GRIGIO);
        y += 12;
    }
    // le marche, una per una, accanto alla verità e al grado del fotogramma
    t.linea_orizzontale(fo.x + 6, fo.x + 620, y, tinta::FOGLIO + 8);
    y += 3;
    static constexpr int M[] = {S, S + 18, S + 40, S + 100, S + 128, S + 288, S + 370, S + 458, S + 578};
    static constexpr const char* TM[] = {"N.", "DI", "FOTOGR.", "GR.", "DICHIARATA", "SI LEGGEVA", "LA VERITÀ", "GIUDIZIO", "PUNTI"};
    for (int k = 0; k < 9; ++k) b7_.disegna(t, M[k], y, TM[k], tinta::S_GRIGIO);
    y += 10;
    if (v.marche.empty()) b7_.disegna(t, fo.x + 6, y, "NESSUNA MARCA: IL TAVOLO NON È STATO FATTO, O È RIMASTO VUOTO", tinta::S_NERO);
    const auto foto = foto_del_tavolo();
    const int righe_max = (fo.y + 402 - y) / 10;
    valore_riga_ = std::clamp(valore_riga_, 0, std::max(static_cast<int>(v.marche.size()) - righe_max, 0));
    for (int k = valore_riga_; k < static_cast<int>(v.marche.size()) && y <= fo.y + 392; ++k) {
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
        b7_.disegna(t, M[4], y, taglia(b7_, dich, 156), c);
        b7_.disegna(t, M[5], y, taglia(b7_, nome_livello(e.letto), 80), tinta::S_GRIGIO);
        b7_.disegna(t, M[6], y, taglia(b7_, maiuscole_t(e.verita), 86), tinta::S_GRIGIO);
        std::string giu = nome_giudizio(e.giudizio);
        if (e.oltre_il_grado) giu += ", OLTRE";
        if (fuori) giu += ", FUORI";
        b7_.disegna(t, M[7], y, taglia(b7_, giu, 118), e.punti < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        b7_.disegna(t, M[8], y, numero(e.punti, 2, true), e.punti < 0.0 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        y += 10;
    }
    b7_.disegna(t, destra(fo) - 8, fo.y + 402, "SU E GIÙ: LE MARCHE · OLTRE: OLTRE IL GRADO, VALE LA METÀ · FUORI: NON È DEL BERSAGLIO", tinta::S_GRIGIO, Allinea::destra);
    (void)d;
}

}  // namespace prizrak
