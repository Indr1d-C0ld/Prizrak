// Il quaderno del pilota: i dati, i comandi e la navigazione. Il disegno delle pagine è in quaderno_fogli.cpp; che cos'è, in quaderno.hpp.

#include "quaderno.hpp"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <exception>
#include <filesystem>
#include <fstream>
#include <sstream>

#include "comandi_dati.hpp"
#include "fogli.hpp"
#include "stato_teatro.hpp"

namespace prizrak {

namespace {

namespace fs = std::filesystem;

std::vector<std::string> lettere_di(const std::string& s) {
    std::vector<std::string> v;
    for (std::size_t i = 0; i < s.size();) {
        std::size_t e = i + 1;
        while (e < s.size() && (static_cast<unsigned char>(s[e]) & 0xC0) == 0x80) ++e;
        v.push_back(s.substr(i, e - i));
        i = e;
    }
    return v;
}

std::string senza_spazi(const std::string& s) {
    const std::size_t a = s.find_first_not_of(' '), b = s.find_last_not_of(' ');
    return a == std::string::npos ? std::string{} : s.substr(a, b - a + 1);
}

// il nome di una missione, dalla sua riga `nome = "…"`: il foglio intero non serve
std::string nome_nel_foglio(const fs::path& f) {
    std::ifstream in(f);
    std::string riga;
    for (int i = 0; i < 80 && std::getline(in, riga); ++i) {
        if (riga.rfind("nome", 0) != 0) continue;
        const std::size_t a = riga.find('"'), b = a == std::string::npos ? a : riga.find('"', a + 1);
        if (b != std::string::npos) return riga.substr(a + 1, b - a - 1);
    }
    return {};
}

}  // namespace

// --- le condizioni in chiaro ---

namespace {

std::string confronto_in_chiaro(const std::string& s, const RigaLibretto* volo) {
    std::istringstream in(s);
    std::vector<std::string> p;
    for (std::string q; in >> q;) p.push_back(q);
    std::string meno;
    if (p.size() >= 5 && p[1] == "-") meno = p[2], p.erase(p.begin() + 1, p.begin() + 3);
    const CampoScheda* c = p.size() >= 3 ? campo_della_scheda(p[0]) : nullptr;
    if (!c) return fogli::maiuscole(s);
    const CampoScheda* m = meno.empty() ? nullptr : campo_della_scheda(meno);
    std::string o = c->etichetta;
    if (m) o += std::string(" MENO ") + m->etichetta;
    if (volo) {
        if (m) {
            const auto a = volo->numero(p[0]), b = volo->numero(meno);
            o += " " + (a && b ? in_unita(*a - *b, c->unita) : std::string("—"));
        } else {
            const std::vector<std::string> v = valore_in_chiaro(*c, *volo);
            o += " " + (v.empty() ? std::string("—") : v.front());
        }
        o += ", SERVE";
    }
    const std::string& segno = p[1];
    o += segno == "=" ? " " : segno == "!=" ? " NON " : segno == "<" ? " MENO DI " : segno == "<=" ? " AL PIÙ " : segno == ">" ? " PIÙ DI " : " ALMENO ";
    std::string valori;
    std::stringstream resto(p[2]);
    for (std::string q; std::getline(resto, q, '|');) {
        std::string t;
        if (const CampoScheda* altro = campo_della_scheda(q); altro && c->come == CampoScheda::Come::numero) t = altro->etichetta;
        else if (c->come == CampoScheda::Come::si_no) t = q == "si" ? "SÌ" : "NO";
        else if (c->come == CampoScheda::Come::parola) t = parola_in_chiaro(p[0], q);
        else if (const auto x = da_numero_libretto(q)) t = c->come == CampoScheda::Come::parte ? in_unita(*x * 100.0, Unita::conto) + " %" : in_unita(*x, c->unita);
        else t = parola_in_chiaro(p[0], q);
        valori += (valori.empty() ? "" : " O ") + t;
    }
    return o + valori;
}

std::string in_chiaro(const std::string& condizione, const RigaLibretto* volo) {
    std::string o;
    for (std::size_t i = 0; i <= condizione.size();) {
        const std::size_t e = std::min(condizione.find(" oppure ", i), condizione.size());
        o += (o.empty() ? "" : "; O ") + confronto_in_chiaro(condizione.substr(i, e - i), volo);
        i = e + 8;
    }
    return o;
}

}  // namespace

std::string condizione_in_chiaro(const std::string& condizione, const RigaLibretto& volo) { return in_chiaro(condizione, &volo); }
std::string condizione_in_chiaro(const std::string& condizione) { return in_chiaro(condizione, nullptr); }

// --- i dati ---

Quaderno::Quaderno(const std::string& dati, const Catalogo* catalogo, const std::vector<std::uint8_t>& legno)
    : dati_(dati), catalogo_(catalogo), b7_(Carattere::carica(dati + "/stile/caratteri/gost_b7.fnt")), b10_(Carattere::carica(dati + "/stile/caratteri/gost_b10.fnt")),
      b10i_(Carattere::carica(dati + "/stile/caratteri/gost_b10i.fnt")), a14_(Carattere::carica(dati + "/stile/caratteri/gost_a14.fnt")), carta_(Palette::carica(dati + "/stile/palette_carta.pal")) {
    try {
        spille_ = std::make_unique<Spille>(Spille::carica(dati + "/stile/spille.bin"));
    } catch (const std::exception& e) {
        perche_senza_spille_ = e.what();   // il quaderno si apre lo stesso, coi nomi e senza disegni
    }
    prepara_fondo(legno);
}

void Quaderno::apri(Contesto c) {
    lascia();
    c_ = std::move(c);
    tel_.terreno(c_.terreno, c_.luoghi, c_.confine);
    guardato_ = c_.del_volo.empty() ? c_.in_uso : c_.del_volo;
    sopra_.clear();
    avviso_.clear(), errore_.clear();
    missioni_.clear();
    for (const std::string& cartella : {dati_ + "/missioni", dati_ + "/addestramento", c_.missioni}) {
        std::error_code e;
        if (cartella.empty() || !fs::is_directory(cartella, e)) continue;
        for (const auto& f : fs::directory_iterator(cartella, e))
            if (f.path().extension() == ".toml")
                if (const std::string stelo = f.path().stem().string(); stelo.rfind("rapida_", 0) != 0) missioni_.emplace(stelo, nome_nel_foglio(f.path()));
    }
    rileggi();
    dir_x_ = dir_y_ = 0;
    // alla prima apertura il nome si chiede, e si può lasciare vuoto
    const Libretto::Stato s = pilota_ >= 0 ? archivio_.piloti[static_cast<std::size_t>(pilota_)].stato : Libretto::Stato::nuovo;
    if (!chiesto_ && c_.servizi && !c_.cartella.empty() && (pilota_ < 0 || archivio_.piloti[static_cast<std::size_t>(pilota_)].nome.empty()) && (s == Libretto::Stato::nuovo || s == Libretto::Stato::buono)) {
        chiesto_ = true;
        sezione_ = Sezione::libretto;
        comincia_a_scrivere(Scrive::nome);
    }
}

void Quaderno::rileggi() {
    libretti_.clear(), valutazioni_.clear(), nastri_.clear();
    tutti_letti_ = false;
    if (!guardato_.empty() && !c_.cartella.empty()) libretti_.push_back({guardato_, Libretto::leggi(file_del_libretto(c_.cartella, guardato_))});
    archivio_ = prizrak::archivio(libretti_, c_.aperta);
    pilota_ = libretti_.empty() ? -1 : 0;
    if (tutti_) leggi_tutti();
    foglio_ = std::min(foglio_, fogli_statistiche() - 1);
    if (const std::vector<int> r = registro(); !r.empty()) base_[0].scelto = {Che::sortita, r.front(), 0}, base_[0].cima[0] = 0;
    lette_.clear();   // i file possono essere cambiati
    if (telemetria_in_vista()) prepara_telemetria();
    sporco_ = true;
}

void Quaderno::leggi_tutti() {
    if (tutti_letti_ || c_.cartella.empty()) return;
    tutti_letti_ = true;
    std::vector<VoceCartella> l = prizrak::libretti(c_.cartella);
    // quello che si guarda c'è sempre, anche se non è un libretto: lo si dice
    if (!guardato_.empty() && std::none_of(l.begin(), l.end(), [&](const VoceCartella& v) { return v.numero == guardato_; })) l.insert(l.end(), libretti_.begin(), libretti_.end());
    libretti_ = std::move(l);
    archivio_ = prizrak::archivio(libretti_, c_.aperta);
    pilota_ = -1;
    for (std::size_t i = 0; i < libretti_.size(); ++i)
        if (libretti_[i].numero == guardato_) pilota_ = static_cast<int>(i);
    valutazioni_.clear();
    sporco_ = true;
}

int Quaderno::fogli_statistiche() const {
    if (tutti_letti_) return libretti_.size() > 1 ? 4 : 3;
    int n = 0;
    std::error_code e;
    if (!c_.cartella.empty() && fs::is_directory(c_.cartella, e))
        for (const auto& f : fs::directory_iterator(c_.cartella, e)) n += f.path().extension() == ".txt" && numero_valido(f.path().stem().string());
    return n > 1 ? 4 : 3;
}

const Valutazione* Quaderno::valutazione(int p) {
    if (!catalogo_ || p < 0 || p >= static_cast<int>(libretti_.size())) return nullptr;
    const auto q = valutazioni_.find(p);
    if (q != valutazioni_.end()) return &q->second;
    return &valutazioni_.emplace(p, valuta(*catalogo_, libretti_[static_cast<std::size_t>(p)].libretto, c_.aperta)).first->second;
}

std::string Quaderno::accanto(const SortitaArchivio& s) const {
    if (!s.f.nastro || c_.cartella.empty()) return {};
    const fs::path nome(*s.f.nastro);
    return nome.filename() == nome && !nome.empty() ? (fs::path(c_.cartella).parent_path() / nome).string() : std::string{};   // un nome, mai una cartella
}

std::string Quaderno::nastro_di(const SortitaArchivio& s) const {
    if (!s.f.nastro || c_.cartella.empty()) return {};
    const auto q = nastri_.find(*s.f.nastro);
    if (q != nastri_.end()) return q->second;
    std::string f = accanto(s);
    std::error_code e;
    if (!f.empty() && !fs::is_regular_file(f, e)) f.clear();
    nastri_[*s.f.nastro] = f;
    return f;
}

std::string Quaderno::nome_missione(const FattiSortita& f) const {
    if (f.genere && *f.genere == "libero") return "VOLO LIBERO";
    if (!f.missione) return "—";
    if (f.missione->rfind("rapida_", 0) == 0) return "VELOCE " + f.missione->substr(7);
    if (const auto q = missioni_.find(*f.missione); q != missioni_.end() && !q->second.empty()) return fogli::maiuscole(q->second);
    return parola_in_chiaro("missione", *f.missione);
}

std::string Quaderno::nome_del_pilota(int p) const {
    if (p < 0 || p >= static_cast<int>(archivio_.piloti.size())) return "";
    return archivio_.piloti[static_cast<std::size_t>(p)].nome;
}

std::vector<int> Quaderno::sortite_di_adesso() const {
    if (!tutti_ && pilota_ < 0) return {};
    return scelte(archivio_, filtro_, tutti_ ? -1 : pilota_);
}

std::string Quaderno::sotto_titolo() const {
    std::string s = nome_filtro(filtro_);
    if (tutti_) {
        const std::size_t n = archivio_.piloti.size();
        s += " · " + std::to_string(n) + (n == 1 ? " PILOTA" : " PILOTI");
    }
    return s;
}

std::vector<int> Quaderno::registro() const {
    std::vector<int> r;
    if (pilota_ >= 0) r = archivio_.piloti[static_cast<std::size_t>(pilota_)].sortite;
    std::reverse(r.begin(), r.end());
    return r;
}

StatoObiettivo Quaderno::stato_di(int i) {
    const auto k = static_cast<std::size_t>(i);
    StatoObiettivo o;
    const Obiettivo& ob = catalogo_->obiettivi[k];
    o.soglia = ob.gradi.empty() ? 1.0 : ob.gradi.front();
    if (!tutti_) {
        if (const Valutazione* v = valutazione(pilota_)) o = v->stati[k];
        return o;
    }
    // il migliore: chi ha più gradi, e a pari gradi chi è più avanti
    bool primo = true;
    for (int p = 0; p < static_cast<int>(libretti_.size()); ++p) {
        const StatoObiettivo& s = valutazione(p)->stati[k];
        if (primo || s.presi() > o.presi() || (s.presi() == o.presi() && s.parte(ob.al_piu) > o.parte(ob.al_piu))) o = s;
        primo = false;
    }
    return o;
}

int Quaderno::piloti_con(int i) {
    int n = 0;
    for (int p = 0; p < static_cast<int>(libretti_.size()); ++p) n += valutazione(p)->stati[static_cast<std::size_t>(i)].presi() > 0;
    return n;
}

bool Quaderno::coperto(int i) {
    if (!catalogo_->obiettivi[static_cast<std::size_t>(i)].nascosto) return false;
    const Valutazione* v = valutazione(pilota_);   // anche guardando tutti i libretti: quello di un altro non si svela
    return !v || v->stati[static_cast<std::size_t>(i)].presi() == 0;
}

std::vector<int> Quaderno::elenco_obiettivi() {
    std::vector<int> o;
    if (!catalogo_) return o;
    struct Voce {
        int i;
        bool coperto;
        std::string quando;   // l'ultima presa
        double parte;
    };
    std::vector<Voce> v;
    for (int i = 0; i < static_cast<int>(catalogo_->obiettivi.size()); ++i) {
        const Obiettivo& ob = catalogo_->obiettivi[static_cast<std::size_t>(i)];
        if (categoria_ >= 0 && ob.categoria != categoria_) continue;
        const StatoObiettivo s = stato_di(i);
        const bool sotto = coperto(i), tutto = s.presi() == static_cast<int>(ob.gradi.size());
        if (mostra_ == Mostra::presi && (sotto || s.presi() == 0)) continue;
        if (mostra_ == Mostra::da_prendere && tutto) continue;
        if (mostra_ == Mostra::vicini && (sotto || tutto || s.parte(ob.al_piu) <= 0.0)) continue;
        Voce q{i, sotto, "", sotto ? 0.0 : tutto ? 1.0 : s.parte(ob.al_piu)};
        if (!sotto && mostra_ != Mostra::vicini)
            for (const auto& g : s.gradi)
                if (g) q.quando = std::max(q.quando, g->quando.empty() ? std::string("0") : g->quando);
        v.push_back(std::move(q));
    }
    std::stable_sort(v.begin(), v.end(), [](const Voce& a, const Voce& b) {
        if (a.coperto != b.coperto) return b.coperto;
        if (a.quando != b.quando) return a.quando > b.quando;
        return a.parte > b.parte;
    });
    for (const Voce& q : v) o.push_back(q.i);
    return o;
}

std::vector<std::string> Quaderno::perche_non_basta(const Obiettivo& o, int grado) const {
    if (pilota_ < 0) return {};
    const std::vector<int>& s = archivio_.piloti[static_cast<std::size_t>(pilota_)].sortite;
    for (auto i = s.rbegin(); i != s.rend(); ++i) {
        const SortitaArchivio& q = archivio_.sortite[static_cast<std::size_t>(*i)];
        if (q.aperta) continue;
        const ObiettivoNelVolo n = nel_volo(o, q.f, true, grado);
        // le prime dicono di che volo si parla: di un altro genere, ripreso o con le regole cambiate non è un tentativo
        bool suo = true;
        for (std::size_t k = 0; k < o.natura && k < n.condizioni.size(); ++k) suo &= n.condizioni[k].regge;
        if (!suo) continue;
        std::vector<std::string> v{"SORTITA " + std::to_string(q.posto) + ", " + nome_missione(q.f)};
        if (n.regge) return v;
        for (const CondizioneNelVolo& c : n.condizioni)
            if (!c.regge) v.push_back(condizione_in_chiaro(c.testo, q.riga));
        return v;
    }
    return {};
}

// --- andare in giro ---

void Quaderno::volta() { ++fruscii_, sporco_ = true, avviso_.clear(); }

void Quaderno::vai(Sezione s, int foglio) {
    if (s != sezione_ || !sopra_.empty() || (s == Sezione::statistiche && foglio != foglio_)) volta();
    sopra_.clear();
    sezione_ = s;
    if (s == Sezione::statistiche) {
        foglio_ = std::clamp(foglio, 0, fogli_statistiche() - 1);
        if (foglio_ == 3) leggi_tutti();
    }
    if (s == Sezione::telemetria) prepara_telemetria();
    sporco_ = true;
}

void Quaderno::tutti_i_libretti(bool si) {
    tutti_ = si;
    if (si) leggi_tutti();
    if (!sopra_.empty()) sopra_.clear();
    if (sezione_ == Sezione::telemetria) prepara_telemetria();
    sporco_ = true;
}

void Quaderno::apri_sortita(int i) {
    if (i < 0 || i >= static_cast<int>(archivio_.sortite.size())) return;
    if (archivio_.sortite[static_cast<std::size_t>(i)].aperta) {
        avviso_ = "QUEL VOLO È ANCORA AL TAVOLO: LA SUA SCHEDA SI APRE COL RAPPORTO CONSEGNATO";
        sporco_ = true;
        return;
    }
    Luogo l;
    l.vista = Vista::scheda, l.sortita = i;
    volta();
    sopra_.push_back(std::move(l));
}

void Quaderno::apri_numero(const Numero& n) {
    Luogo l;
    l.vista = Vista::elenco, l.numero = n;
    l.sotto = sezione_ == Sezione::statistiche ? sotto_titolo() : std::string("PERSONALI");
    volta();
    sopra_.push_back(std::move(l));
}

void Quaderno::apri_titolare() {
    if (vista() == Vista::titolare) return;
    sopra_.clear();
    leggi_tutti();
    Luogo l;
    l.vista = Vista::titolare, l.sortita = std::max(pilota_, 0);
    l.scelto = {Che::pilota, std::max(pilota_, 0), 0};
    l.cima[0] = std::max(pilota_ - 8, 0);
    volta();
    sopra_.push_back(std::move(l));
}

void Quaderno::apri_obiettivo(const std::string& id) {
    vai(Sezione::obiettivi);
    categoria_ = -1, mostra_ = Mostra::tutti, tutti_ = false;
    obiettivo_ = id;
    const std::vector<int> v = elenco_obiettivi();
    for (std::size_t k = 0; k < v.size(); ++k)
        if (catalogo_->obiettivi[static_cast<std::size_t>(v[k])].id == id) {
            luogo().scelto = {Che::obiettivo, v[k], 0};
            luogo().cima[0] = std::max(static_cast<int>(k) / quaderno::COLONNE - quaderno::FILE + 1, 0);
        }
    sporco_ = true;
}

void Quaderno::indietro() {
    if (sopra_.empty()) return;
    volta();
    sopra_.pop_back();
    if (telemetria_in_vista()) prepara_telemetria();
}

void Quaderno::usa(int p) {
    if (p < 0 || p >= static_cast<int>(archivio_.piloti.size())) return;
    const PilotaArchivio& q = archivio_.piloti[static_cast<std::size_t>(p)];
    if (q.stato == Libretto::Stato::futuro || q.stato == Libretto::Stato::estraneo || q.stato == Libretto::Stato::illeggibile) {
        errore_ = q.stato == Libretto::Stato::futuro ? "È DI UNA VERSIONE PIÙ NUOVA DEL GIOCO: SI LEGGE, NON CI SI SCRIVE" : q.stato == Libretto::Stato::estraneo ? "QUEL FILE NON È UN LIBRETTO" : "IL FILE C'È, MA NON SI APRE";
        sporco_ = true;
        return;
    }
    guardato_ = c_.in_uso = q.numero;
    if (c_.scegli) c_.scegli(guardato_);
    sopra_.clear();
    sezione_ = Sezione::libretto;
    tel_a_ = tel_b_ = {};
    volta();
    rileggi();
    avviso_ = "DAL PROSSIMO VOLO SI SCRIVE QUI";
}

// --- il nome ---

void Quaderno::comincia_a_scrivere(Scrive che) {
    if (!c_.servizi || c_.cartella.empty()) return;
    scrive_ = che;
    errore_.clear();
    const int p = vista() == Vista::titolare ? luogo().sortita : pilota_;
    bozza_ = che == Scrive::nome ? nome_del_pilota(p) : std::string{};
    c_.servizi->scrittura(true);
    sporco_ = true;
}

void Quaderno::finisci_di_scrivere(bool conferma) {
    if (scrive_ == Scrive::no) return;
    const int p = vista() == Vista::titolare ? luogo().sortita : pilota_;
    const std::string nome = senza_spazi(bozza_), era = nome_del_pilota(p);
    const bool nuovo = scrive_ == Scrive::nuovo;
    if (conferma && !(nome.empty() && era.empty() && !nuovo) && !(nome == era && !nuovo)) {
        std::string perche, numero = nuovo ? numero_libero(c_.cartella) : p >= 0 ? archivio_.piloti[static_cast<std::size_t>(p)].numero : c_.in_uso.empty() ? numero_libero(c_.cartella) : c_.in_uso;
        EsitoScrittura e = EsitoScrittura::negata;
        if (nome_valido(nome, &perche)) e = nomina_libretto(c_.cartella, numero, nome, &perche);
        if (e == EsitoScrittura::negata || e == EsitoScrittura::fallita) {
            errore_ = fogli::maiuscole(perche.empty() ? std::string("non si riesce a scrivere il libretto") : perche);
            sporco_ = true;
            return;   // si resta a scrivere, con l'errore sotto
        }
        if (nuovo || c_.in_uso.empty()) {
            c_.in_uso = guardato_ = numero;
            if (c_.scegli) c_.scegli(numero);
        }
        scrive_ = Scrive::no;
        const bool titolare = vista() == Vista::titolare;
        sopra_.clear();
        rileggi();
        if (titolare) apri_titolare();
    }
    scrive_ = Scrive::no;
    errore_.clear();
    c_.servizi->scrittura(false);
    sporco_ = true;
}

void Quaderno::passo_scrittura(const ComandiBanco& c) {
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro)
        for (const Cella& q : celle())
            if (contiene(q.r, c.clic.x, c.clic.y) && (q.che == Che::conferma || q.che == Che::lascia)) return finisci_di_scrivere(q.che == Che::conferma);
    if (c.indietro) return finisci_di_scrivere(false);
    const std::string testo = c_.servizi->scritto();
    for (const std::string& l : lettere_di(testo)) {
        if (l == "\x1b") return finisci_di_scrivere(false);
        if (l == "\n") {
            finisci_di_scrivere(true);
            return;
        }
        std::vector<std::string> v = lettere_di(bozza_);
        if (l == "\b") {
            if (!v.empty()) bozza_.resize(bozza_.size() - v.back().size());
        } else if (static_cast<unsigned char>(l[0]) >= 0x20 && l != "|" && static_cast<int>(v.size()) < NOME_MASSIMO && b10i_.sa_scrivere(l)) {
            bozza_ += l;
        } else {
            continue;
        }
        errore_.clear();
        sporco_ = true;
    }
    if (c.conferma && testo.empty()) finisci_di_scrivere(true);   // senza finestra Invio arriva come comando
}

// --- le celle ---

void Quaderno::aggiorna() {
    if (!sporco_) return;
    SpiaScritte* const spia = std::exchange(spia_scritte, nullptr);
    componi(pagina_);
    if (!scelta() && std::any_of(celle_.begin(), celle_.end(), [](const Cella& c) { return c.frecce; })) {
        // quella di prima non si vede più: la più simile, se no la prima
        const Posto era = luogo().scelto;
        const Cella* meglio = nullptr;
        for (const Cella& c : celle_)
            if (c.frecce && (!meglio || (meglio->che != era.che && c.che == era.che))) meglio = &c;
        luogo().scelto = {meglio->che, meglio->a, meglio->b};
        componi(pagina_);
    }
    spia_scritte = spia;
    sporco_ = false;
}

const std::vector<Quaderno::Cella>& Quaderno::celle() {
    aggiorna();
    return celle_;
}

const Quaderno::Cella* Quaderno::scelta() const {
    const Posto& s = (sopra_.empty() ? const_cast<Quaderno*>(this)->luogo() : sopra_.back()).scelto;
    for (const Cella& c : celle_)
        if (c.frecce && c.che == s.che && c.a == s.a && c.b == s.b) return &c;
    return nullptr;
}

void Quaderno::disegna(Tela& t) {
    aggiorna();
    if (spia_scritte) {
        componi(t);   // le scritte si contano disegnandole
        return;
    }
    std::copy_n(pagina_.dati(), static_cast<std::size_t>(TELA.w) * TELA.h, t.riga(0));
    // sotto il mouse: due punti sì e due no, a matita
    if (mx_ < 0) return;
    for (auto c = celle_.rbegin(); c != celle_.rend(); ++c) {
        if (!contiene(c->r, mx_, my_)) continue;
        if (&*c == scelta()) break;
        const Rettangolo& r = c->r;
        for (int x = r.x; x < prizrak::destra(r); ++x)
            if (x & 2) t.pixel(x, r.y, tinta::GRAFITE), t.pixel(x, fondo(r) - 1, tinta::GRAFITE);
        for (int y = r.y; y < fondo(r); ++y)
            if (y & 2) t.pixel(r.x, y, tinta::GRAFITE), t.pixel(prizrak::destra(r) - 1, y, tinta::GRAFITE);
        break;
    }
}

void Quaderno::muovi(int dx, int dy) {
    aggiorna();
    const Cella* qui = scelta();
    if (!qui) return;
    const Cella da = *qui;
    const auto prendi = [&](const Cella& c) {
        luogo().scelto = {c.che, c.a, c.b};
        segui(c);
    };
    const auto mezzo = [](const Rettangolo& r) { return std::pair{r.x * 2 + r.w, r.y * 2 + r.h}; };
    const auto [mx, my] = mezzo(da.r);
    if (dy != 0 && da.lista >= 0) {
        const int voluta = da.riga + dy;
        if (voluta >= 0 && voluta < da.righe) {
            for (int volta = 0; volta < 2; ++volta) {
                const Cella* meglio = nullptr;
                for (const Cella& c : celle_)
                    if (c.frecce && c.lista == da.lista && c.riga == voluta && (!meglio || std::abs(mezzo(c.r).first - mx) < std::abs(mezzo(meglio->r).first - mx))) meglio = &c;
                if (meglio) {
                    if (meglio->che == Che::obiettivo) obiettivo_ = catalogo_->obiettivi[static_cast<std::size_t>(meglio->a)].id;
                    return prendi(*meglio);
                }
                luogo().cima[static_cast<std::size_t>(da.lista)] += dy;
                sporco_ = true;
                // la pagina si rifà con la riga nuova in vista, e la scelta ci va sopra
                SpiaScritte* const spia = std::exchange(spia_scritte, nullptr);
                componi(pagina_);
                spia_scritte = spia;
            }
            return;
        }
    }
    const Cella* meglio = nullptr;
    long peso = 0;
    for (const Cella& c : celle_) {
        if (!c.frecce || (c.che == da.che && c.a == da.a && c.b == da.b) || (dy != 0 && da.lista >= 0 && c.lista == da.lista)) continue;
        const auto [cx, cy] = mezzo(c.r);
        const long avanti = dx != 0 ? static_cast<long>(cx - mx) * dx : static_cast<long>(cy - my) * dy, di_lato = std::labs(dx != 0 ? cy - my : cx - mx);
        if (avanti <= 0) continue;
        // chi sta sulla stessa riga (o colonna) viene prima di tutti
        const bool in_fila = dx != 0 ? c.r.y < fondo(da.r) && da.r.y < fondo(c.r) : c.r.x < prizrak::destra(da.r) && da.r.x < prizrak::destra(c.r);
        const long p = avanti + (in_fila ? 0 : 400 + 3 * di_lato);
        if (!meglio || p < peso) meglio = &c, peso = p;
    }
    if (!meglio) return;
    prendi(*meglio);
    if (meglio->che == Che::obiettivo) obiettivo_ = catalogo_->obiettivi[static_cast<std::size_t>(meglio->a)].id;
}

void Quaderno::scorri(int righe) {
    aggiorna();
    // l'elenco sotto il mouse, o il primo della pagina
    const Cella* quale = nullptr;
    for (const Cella& c : celle_)
        if (c.lista >= 0 && (!quale || ((quale->r.x < TELA.w / 2) != (mx_ < TELA.w / 2) && (c.r.x < TELA.w / 2) == (mx_ < TELA.w / 2)))) quale = &c;
    if (!quale) return;
    int prima = quale->righe, ultima = 0;
    for (const Cella& c : celle_)
        if (c.lista == quale->lista) prima = std::min(prima, c.riga), ultima = std::max(ultima, c.riga);
    const int viste = ultima - prima + 1;
    luogo().cima[static_cast<std::size_t>(quale->lista)] = std::clamp(prima + righe, 0, std::max(quale->righe - viste, 0));
    sporco_ = true;
}

// quello che sta accanto segue la scelta: la missione a destra della sua riga, la scheda del libretto
void Quaderno::segui(const Cella& c) {
    if (c.che == Che::pilota || (sopra_.empty() && sezione_ == Sezione::statistiche && foglio_ == 1 && c.lista == 0)) luogo().sortita = c.che == Che::pilota ? c.a : c.riga;
    sporco_ = true;
}

void Quaderno::scegli_e_apri(const Cella& q) {
    const Cella c = q;   // la pagina può rifarsi sotto
    if (c.frecce) luogo().scelto = {c.che, c.a, c.b};
    segui(c);
    apri_cella(c);
}

void Quaderno::apri_cella(const Cella& q) {
    const Cella c = q;   // la pagina può rifarsi sotto
    switch (c.che) {
        case Che::linguetta: vai(static_cast<Sezione>(c.a), foglio_); break;
        case Che::titolare: apri_titolare(); break;
        case Che::chiudi: chiude_ = true; break;
        case Che::foglio: vai(Sezione::statistiche, c.a); break;
        case Che::filtro:
            filtro_ = static_cast<FiltroSortite>((static_cast<int>(filtro_) + 1) % N_FILTRI_SORTITE);
            volta();
            break;
        case Che::ambito:
            volta();
            tutti_i_libretti(!tutti_);
            break;
        case Che::numero:
            if (c.a >= 0 && c.a < static_cast<int>(numeri_.size())) apri_numero(Numero(numeri_[static_cast<std::size_t>(c.a)]));
            break;
        case Che::sortita: apri_sortita(c.a); break;
        case Che::categoria:
            categoria_ = c.a;
            luogo().cima[0] = 0;
            volta();
            break;
        case Che::mostra:
            mostra_ = static_cast<Mostra>((static_cast<int>(mostra_) + 1) % 4);
            luogo().cima[0] = 0;
            volta();
            break;
        case Che::obiettivo: {
            const std::string id = catalogo_->obiettivi[static_cast<std::size_t>(c.a)].id;
            if (vista() == Vista::scheda) return apri_obiettivo(id);   // dagli obiettivi dati da una sortita alla loro spilla
            if (obiettivo_ != id) {
                obiettivo_ = id;
                break;
            }
            // già scelto: la sortita che l'ha dato
            if (coperto(c.a)) break;
            const StatoObiettivo s = stato_di(c.a);
            for (int g = 2; g >= 0; --g)
                if (const auto& p = s.gradi[static_cast<std::size_t>(g)])
                    for (std::size_t i = 0; i < archivio_.sortite.size(); ++i)
                        if (archivio_.sortite[i].f.chiave == p->chiave) return apri_sortita(static_cast<int>(i));
            break;
        }
        case Che::missione: break;   // la scelta basta: la pagina di destra è la sua
        case Che::rivedi:
            nastro_ = c.a >= 0 && c.a < static_cast<int>(archivio_.sortite.size()) ? nastro_di(archivio_.sortite[static_cast<std::size_t>(c.a)]) : std::string{};
            if (nastro_.empty()) avviso_ = "IL NASTRO DI QUEL VOLO NON C'È PIÙ";
            break;
        case Che::pilota:
            luogo().sortita = c.a;
            errore_.clear();
            break;
        case Che::usa: usa(c.a); break;
        case Che::nomina: comincia_a_scrivere(Scrive::nome); break;
        case Che::nuovo: comincia_a_scrivere(Scrive::nuovo); break;
        case Che::pagina:
            luogo().pagina += c.a;
            volta();
            break;
        case Che::conferma: finisci_di_scrivere(true); break;
        case Che::lascia: finisci_di_scrivere(false); break;
        case Che::telemetria: apri_telemetria(c.a); break;
        case Che::tel_foglio: tel_.foglio(static_cast<FoglioTelemetria::Foglio>(c.a)), ++fruscii_; break;
        case Che::tel_scegli: apri_scelta(c.a == 1); break;
        case Che::tel_sortita: {
            const bool seconda = luogo().pagina == 1;
            const int i = c.a;
            if (archivio_.sortite[static_cast<std::size_t>(i)].aperta) {
                avviso_ = "QUEL VOLO È ANCORA AL TAVOLO: LA SUA TELEMETRIA SI APRE COL RAPPORTO CONSEGNATO";
                break;
            }
            if (telemetria_di(i)) {
                sopra_.pop_back();
                volta();
                if (seconda) confronta(i);
                else tel_a_ = quale(i), tel_b_ = {}, carica_telemetria(true);
            } else {
                comincia_a_rifare(i, seconda);
            }
            break;
        }
        case Che::tel_togli: confronta(-1); break;
        case Che::tel_rivedi:
            if (const int i = trova(tel_a_); i >= 0) nastro_ = nastro_di(archivio_.sortite[static_cast<std::size_t>(i)]);
            if (nastro_.empty()) avviso_ = "IL NASTRO DI QUEL VOLO NON C'È PIÙ: RESTANO I GRAFICI";
            else passo_nastro_ = tel_.passo_al_cursore();
            break;
        case Che::tel_csv: scrive_csv(); break;
        case Che::tel_tutto: tel_.tutto(); break;
        case Che::tel_zoom: tel_.ingrandisci(c.a, tel_.cursore()); break;
        case Che::tel_allinea: tel_.allinea_dopo(); break;
        case Che::tel_scambia:
            if (tel_.a_confronto()) {
                // il cursore resta sullo stesso istante, e la finestra pure
                const int u = tel_.cursore() + tel_.spostamento(), da = tel_.da() + tel_.spostamento(), quanti = tel_.a() - tel_.da() + 1;
                std::swap(tel_a_, tel_b_);
                carica_telemetria(false);
                tel_.finestra(da, quanti), tel_.cursore(u);
            }
            break;
        case Che::tel_rifai: comincia_a_rifare(c.a, false); break;
        case Che::tel_radar: tel_.altri_radar_dopo(); break;
        case Che::tel_smetti: rifa_.reset(); break;
    }
    sporco_ = true;
}

Quaderno::Esito Quaderno::passo(const ComandiBanco& c) {
    nastro_.clear(), chiude_ = false, passo_nastro_ = 0, chiede_di_rifare_ = false;
    if (scrive_ != Scrive::no) {
        passo_scrittura(c);
        return Esito::resta;
    }
    if (tel_.pronta()) sporco_ = true;   // la carta della rotta è stesa
    if (c.laser) return Esito::chiudi;
    if (rifa_) {
        // intanto si può solo smettere
        bool basta = c.indietro;
        if (c.clic.tipo == ClicSchermo::Tipo::sinistro)
            for (const Cella& q : celle()) basta |= q.che == Che::tel_smetti && contiene(q.r, c.clic.x, c.clic.y);
        if (basta) rifa_.reset(), avviso_ = "SMESSO: LA TELEMETRIA NON È STATA RIFATTA", sporco_ = true;
        return Esito::resta;
    }
    if (c.indietro) {
        if (sopra_.empty()) return Esito::chiudi;
        indietro();
        return Esito::resta;
    }
    if (c.mfd_tasto >= 0 && c.mfd_tasto <= 3) {
        // dalla scheda di una sortita il 3 apre la sua telemetria, non l'ultima guardata
        if (c.mfd_tasto == 2 && vista() == Vista::scheda) apri_telemetria(luogo().sortita);
        else if (c.mfd_tasto != 2 || !telemetria_in_vista()) vai(static_cast<Sezione>(c.mfd_tasto), foglio_);
    }
    if (c.mfd_tasto == 9) apri_titolare();
    if (telemetria_in_vista() && !tel_.vuoto()) return passo_telemetria(c);
    if (sopra_.empty() && (sezione_ == Sezione::statistiche || sezione_ == Sezione::obiettivi)) {
        if (c.mfd_tasto == 4) apri_cella({{}, sezione_ == Sezione::obiettivi ? Che::mostra : Che::filtro});
        if (c.mfd_tasto == 5) apri_cella({{}, Che::ambito});
    }
    if (c.bersaglio != 0) {
        // PagSu e PagGiù: una pagina di elenco, un foglio delle statistiche, una categoria
        const int v = c.bersaglio > 0 ? 1 : -1;
        if (vista() == Vista::scheda) luogo().pagina += v, sporco_ = true;
        else if (!sopra_.empty() || sezione_ == Sezione::libretto) mx_ = sopra_.empty() || vista() == Vista::elenco ? TELA.w - 1 : 0, scorri(v * (quaderno::RIGHE_REGISTRO - 1)), mx_ = -1;
        else if (sezione_ == Sezione::statistiche) vai(sezione_, (foglio_ + v + fogli_statistiche()) % fogli_statistiche());
        else if (catalogo_ && sezione_ == Sezione::obiettivi) {
            const int n = static_cast<int>(catalogo_->categorie.size()) + 1;
            apri_cella({{}, Che::categoria, (categoria_ + 1 + v + n) % n - 1});
        }
    }
    if (c.volo.riparti) {
        aggiorna();
        const Cella* s = scelta();
        const int i = vista() == Vista::scheda ? luogo().sortita : s && s->che == Che::sortita ? s->a : -1;
        if (i >= 0 && !archivio_.sortite[static_cast<std::size_t>(i)].aperta) apri_cella({{}, Che::rivedi, i});
    }
    // le frecce: al tocco, e poi tenute si ripetono
    if (c.volo.dir_x != dir_x_ || c.volo.dir_y != dir_y_) dir_x_ = c.volo.dir_x, dir_y_ = c.volo.dir_y, tenuto_ = 0;
    if ((dir_x_ != 0 || dir_y_ != 0) && (tenuto_ == 0 || (tenuto_ > 24 && tenuto_ % 3 == 0))) {
        if (dir_y_ != 0) muovi(0, dir_y_ > 0 ? 1 : -1);
        else muovi(dir_x_ > 0 ? 1 : -1, 0);
    }
    ++tenuto_;
    if (c.conferma) {
        aggiorna();
        if (const Cella* s = scelta()) apri_cella(*s);
    }
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
        aggiorna();
        for (auto q = celle_.rbegin(); q != celle_.rend(); ++q)
            if (contiene(q->r, c.clic.x, c.clic.y)) {
                scegli_e_apri(Cella(*q));
                break;
            }
    }
    if (c.clic.tipo == ClicSchermo::Tipo::ingrandisci || c.clic.tipo == ClicSchermo::Tipo::riduci) mx_ = c.clic.x, scorri(c.clic.tipo == ClicSchermo::Tipo::ingrandisci ? -3 : 3);
    return chiude_ ? Esito::chiudi : chiede_di_rifare_ ? Esito::rifai : nastro_.empty() ? Esito::resta : Esito::rivedi;
}

}  // namespace prizrak
