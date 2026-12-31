// Il quaderno del pilota: la sezione TELEMETRIA (nodo 121). Quale sortita si guarda e con quale si confronta, i comandi, i fogli vuoti, la scelta da un elenco, la
// telemetria rifatta da un nastro. I grafici sono in foglio_telemetria.cpp; il file, in telemetria_volo.hpp.
//
// Di una sortita ci sono tre casi: ha il suo `.tel`, e si legge; non ce l'ha ma c'è il nastro, e si rifà rigiocandolo, solo se chi gioca lo chiede; non c'è né
// l'uno né l'altro, e lo si dice. Di un volo ancora al tavolo non si apre niente.

#include <algorithm>
#include <cmath>
#include <filesystem>

#include "fogli.hpp"
#include "quaderno.hpp"

namespace prizrak {

namespace {

using namespace quaderno;
using fogli::tinta8;
namespace z = telemetria;

constexpr int NERO = tinta::S_NERO, GRIGIO = tinta::GRAFITE + 1, ROSSO = tinta::MATITA_ROSSA, BLU = tinta::MATITA_BLU;

std::string giorno(const FattiSortita& f) {
    const std::string s = quando_a_parole(f.quando ? &*f.quando : nullptr);
    return s.size() >= 10 ? s.substr(0, 6) + s.substr(8, 2) : s;
}

// un file con la sua cartella, che stia nel piede: del percorso lungo si tiene la fine
std::string dove(const Carattere& f, const std::string& file, int larghezza) {
    if (f.misura(file) <= larghezza) return file;
    const std::filesystem::path p(file);
    std::filesystem::path fine = p.filename();
    for (std::filesystem::path su = p.parent_path(); su.has_filename(); su = su.parent_path()) {
        if (f.misura(".../" + (su.filename() / fine).string()) > larghezza) break;
        fine = su.filename() / fine;
    }
    return ".../" + fine.string();
}

}  // namespace

// --- quale ---

int Quaderno::trova(const Quale& q) const {
    if (q.posto == 0) return -1;
    for (std::size_t i = 0; i < archivio_.sortite.size(); ++i) {
        const SortitaArchivio& s = archivio_.sortite[i];
        if (s.posto == q.posto && archivio_.piloti[static_cast<std::size_t>(s.pilota)].numero == q.libretto) return static_cast<int>(i);
    }
    return -1;
}

Quaderno::Quale Quaderno::quale(int i) const {
    if (i < 0 || i >= static_cast<int>(archivio_.sortite.size())) return {};
    const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(i)];
    return {archivio_.piloti[static_cast<std::size_t>(s.pilota)].numero, s.posto};
}

std::shared_ptr<const TelemetriaVolo> Quaderno::telemetria_di(int i, std::string* perche) {
    const auto no = [&](const std::string& p) {
        if (perche) *perche = p;
        return std::shared_ptr<const TelemetriaVolo>{};
    };
    if (i < 0 || i >= static_cast<int>(archivio_.sortite.size())) return no("NON C'È");
    const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(i)];
    if (s.aperta) return no("QUEL VOLO È ANCORA AL TAVOLO");   // la verità non si anticipa
    const std::string nastro = accanto(s);
    if (nastro.empty() || !s.f.chiave) return no("DI QUESTO VOLO NON È RIMASTO UN NASTRO");
    const std::string file = file_tel(nastro);
    if (const auto q = lette_.find(file); q != lette_.end() && q->second->chiave() == *s.f.chiave) return q->second;
    LetturaTel l = leggi_tel(file, *s.f.chiave);
    if (!l.buona() || l.t.vuota()) return no(l.stato == LetturaTel::Stato::manca ? "QUESTO VOLO NON HA IL SUO FILE DI TELEMETRIA" : "IL FILE DI TELEMETRIA " + (l.buona() ? std::string("È VUOTO") : perche_non_si_usa(l.stato)));
    if (lette_.size() >= 24) lette_.clear();   // chi li usa se li tiene
    return lette_.emplace(file, std::make_shared<const TelemetriaVolo>(std::move(l.t))).first->second;
}

void Quaderno::prepara_telemetria() {
    const std::vector<int> r = registro();
    const Quale ultima = r.empty() ? Quale{} : quale(r.front());
    if (vista() != Vista::telemetria && (trova(tel_a_) < 0 || !(ultima == tel_ultima_))) {
        // la prima volta, e dopo un volo nuovo: l'ultima sortita che ce l'ha
        Quale scelta, ripiego;
        for (const int i : r) {
            if (archivio_.sortite[static_cast<std::size_t>(i)].aperta) continue;
            if (ripiego.posto == 0 || (nastro_di(archivio_.sortite[static_cast<std::size_t>(trova(ripiego))]).empty() && !nastro_di(archivio_.sortite[static_cast<std::size_t>(i)]).empty())) ripiego = quale(i);
            if (telemetria_di(i)) {
                scelta = quale(i);
                break;
            }
        }
        tel_a_ = scelta.posto ? scelta : ripiego, tel_b_ = {};
        tel_ultima_ = ultima;
    }
    carica_telemetria(false);
}

void Quaderno::carica_telemetria(bool da_capo) {
    perche_a_.clear();
    const int a = trova(tel_a_);
    const auto prima = telemetria_di(a, &perche_a_);
    const auto seconda = prima && tel_b_.posto ? telemetria_di(trova(tel_b_)) : nullptr;
    if (!seconda) tel_b_ = {};
    tel_.imposta(prima, seconda, da_capo);
    sporco_ = true;
}

void Quaderno::apri_telemetria(int i) {
    if (i < 0 || i >= static_cast<int>(archivio_.sortite.size())) return;
    if (archivio_.sortite[static_cast<std::size_t>(i)].aperta) {
        avviso_ = "QUEL VOLO È ANCORA AL TAVOLO: LA SUA TELEMETRIA SI APRE COL RAPPORTO CONSEGNATO";
        sporco_ = true;
        return;
    }
    if (const Quale q = quale(i); !(q == tel_a_)) tel_a_ = q, tel_b_ = {};
    if (const std::vector<int> r = registro(); !r.empty()) tel_ultima_ = quale(r.front());
    Luogo l;
    l.vista = Vista::telemetria, l.sortita = i;
    volta();
    sopra_.push_back(std::move(l));
    carica_telemetria(false);
}

void Quaderno::confronta(int i) {
    tel_b_ = quale(i);
    std::string perche;
    if (tel_b_.posto && !telemetria_di(i, &perche)) avviso_ = perche;
    carica_telemetria(false);
}

void Quaderno::apri_scelta(bool seconda) {
    const Quale a = tel_a_, b = tel_b_;
    leggi_tutti();   // anche gli altri piloti di questo computer
    tel_a_ = a, tel_b_ = b;
    Luogo l;
    l.vista = Vista::scelta_telemetria, l.pagina = seconda ? 1 : 0;
    volta();
    sopra_.push_back(std::move(l));
    // si parte da quella di adesso, o dalla prima dell'elenco
    const std::vector<int> v = da_scegliere();
    const int qui = trova(seconda ? tel_b_ : tel_a_);
    const auto p = std::find(v.begin(), v.end(), qui);
    if (p != v.end()) luogo().scelto = {Che::tel_sortita, qui, 0}, luogo().cima[0] = std::max(static_cast<int>(p - v.begin()) - 8, 0);
    else if (!v.empty()) luogo().scelto = {Che::tel_sortita, v.front(), 0};
}

std::vector<int> Quaderno::da_scegliere() const {
    const bool seconda = !sopra_.empty() && sopra_.back().vista == Vista::scelta_telemetria && sopra_.back().pagina == 1;
    const int a = trova(tel_a_);
    std::vector<int> v;
    for (int i = 0; i < static_cast<int>(archivio_.sortite.size()); ++i)
        if (!seconda || i != a) v.push_back(i);
    // prima la stessa missione, se si confronta; poi le sortite di chi si guarda; poi dalla più recente
    const auto& s = archivio_.sortite;
    const auto stessa = [&](int i) { return seconda && a >= 0 && s[static_cast<std::size_t>(i)].f.missione == s[static_cast<std::size_t>(a)].f.missione && s[static_cast<std::size_t>(i)].f.genere == s[static_cast<std::size_t>(a)].f.genere; };
    std::stable_sort(v.begin(), v.end(), [&](int p, int q) {
        if (stessa(p) != stessa(q)) return stessa(p);
        const SortitaArchivio &x = s[static_cast<std::size_t>(p)], &y = s[static_cast<std::size_t>(q)];
        if ((x.pilota == pilota_) != (y.pilota == pilota_)) return x.pilota == pilota_;
        if (x.pilota != y.pilota) return x.pilota < y.pilota;
        return x.posto > y.posto;
    });
    return v;
}

std::string Quaderno::nome_telemetria(int i, bool corto) const {
    if (i < 0) return "—";
    const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(i)];
    const PilotaArchivio& p = archivio_.piloti[static_cast<std::size_t>(s.pilota)];
    std::string o = (corto ? "" : "SORTITA ") + std::to_string(s.posto);
    if (s.pilota != pilota_) o += corto ? " DI " + p.numero : " DEL LIBRETTO " + p.numero;
    return o + ", " + nome_missione(s.f);
}

// --- rifarla dal nastro ---

void Quaderno::comincia_a_rifare(int i, bool seconda) {
    if (i < 0) return;
    const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(i)];
    nastro_ = s.aperta || !s.f.chiave ? std::string{} : nastro_di(s);
    if (nastro_.empty()) {
        avviso_ = s.aperta ? "QUEL VOLO È ANCORA AL TAVOLO" : "NON C'È PIÙ NEMMENO IL NASTRO: LA TELEMETRIA DI QUEL VOLO NON SI PUÒ RIAVERE";
        return;
    }
    rifa_ = Rifacimento{quale(i), seconda, 0.0};
    avviso_.clear();
    chiede_di_rifare_ = true;
}

void Quaderno::avanzamento(double parte) {
    if (!rifa_) return;
    // la pagina si ridisegna solo quando la barra si muove
    if (std::floor(parte * 320.0) != std::floor(rifa_->parte * 320.0)) sporco_ = true;
    rifa_->parte = std::clamp(parte, 0.0, 1.0);
}

void Quaderno::rifatta(const std::optional<TelemetriaVolo>& t, const std::string& perche) {
    if (!rifa_) return;
    const Rifacimento r = *rifa_;
    rifa_.reset();
    sporco_ = true;
    const int i = trova(r.quale);
    if (i < 0) return;
    const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(i)];
    if (!t || !s.f.chiave || t->chiave() != *s.f.chiave) {
        avviso_ = "LA TELEMETRIA NON SI RIFÀ: " + (perche.empty() ? std::string("QUEL NASTRO È DI UN ALTRO VOLO") : perche);
        return;
    }
    const std::string file = file_tel(accanto(s));
    lette_[file] = std::make_shared<const TelemetriaVolo>(*t);
    std::string male;
    avviso_ = salva_tel(*t, file, &male) ? "RIFATTA, E MESSA ACCANTO AL NASTRO: " + dove(b7_, file, 560) : "RIFATTA, MA NON SI PUÒ SCRIVERE ACCANTO AL NASTRO: VALE FINCHÉ IL QUADERNO È APERTO";
    const std::string detto = avviso_;
    if (vista() == Vista::scelta_telemetria) volta(), sopra_.pop_back();
    if (r.seconda) tel_b_ = r.quale;
    else if (!(tel_a_ == r.quale)) tel_a_ = r.quale, tel_b_ = {};
    carica_telemetria(!r.seconda);
    avviso_ = detto;
}

bool Quaderno::scrive_csv() {
    const int i = trova(tel_a_);
    sporco_ = true;
    if (i < 0 || tel_.vuoto()) return false;
    const std::string file = file_csv(accanto(archivio_.sortite[static_cast<std::size_t>(i)]));
    std::string perche;
    const bool fatto = salva_csv(*tel_.prima()->t, file, &perche);
    avviso_ = fatto ? "SCRITTO IL .CSV: " + dove(b7_, file, TELA.w - 160) : "IL .CSV NON SI PUÒ SCRIVERE: " + dove(b7_, perche, TELA.w - 240);
    return fatto;
}

void Quaderno::lascia() {
    tel_.terreno(nullptr, nullptr, nullptr);
    c_.terreno = nullptr, c_.luoghi = nullptr, c_.confine = nullptr;
    rifa_.reset();
}

// --- i comandi, coi grafici davanti ---

Quaderno::Esito Quaderno::passo_telemetria(const ComandiBanco& c) {
    using F = FoglioTelemetria;
    const std::string era = avviso_;
    const auto fa = [&] { avviso_.clear(), sporco_ = true; };
    if (c.bersaglio != 0) fa(), tel_.foglio(static_cast<F::Foglio>((static_cast<int>(tel_.foglio()) + (c.bersaglio > 0 ? 1 : F::N_FOGLI - 1)) % F::N_FOGLI)), ++fruscii_;
    // il cursore: un secondo al tocco; tenuto corre, e più lo si tiene più corre
    const int dx = c.volo.dir_x > 0 ? 1 : c.volo.dir_x < 0 ? -1 : 0, dy = c.volo.dir_y > 0 ? 1 : c.volo.dir_y < 0 ? -1 : 0;
    if (dx != dir_x_ || dy != dir_y_) dir_x_ = dx, dir_y_ = dy, tenuto_ = 0;
    const int visti = tel_.a() - tel_.da() + 1;
    if (dx != 0 && (tenuto_ == 0 || tenuto_ > 24)) fa(), tel_.cursore(tel_.cursore() + dx * (tenuto_ <= 60 ? 1 : std::max(visti / (tenuto_ <= 150 ? 240 : 120), 1)));
    if (dy != 0 && (tenuto_ == 0 || (tenuto_ > 24 && tenuto_ % 12 == 0))) fa(), tel_.evento(dy);
    ++tenuto_;
    // ingrandire e scorrere
    const int zoom = c.volo.manetta_dir > 0 ? 1 : c.volo.manetta_dir < 0 ? -1 : 0, lato = c.volo.pedale > 0 ? 1 : c.volo.pedale < 0 ? -1 : 0;
    zoom_tenuto_ = zoom == 0 ? 0 : zoom_tenuto_ + 1, pedale_tenuto_ = lato == 0 ? 0 : pedale_tenuto_ + 1;
    if (zoom != 0 && zoom_tenuto_ % 20 == 1) fa(), tel_.ingrandisci(zoom, tel_.cursore());
    if (c.campo_stretto || c.campo_largo) fa(), tel_.ingrandisci(c.campo_stretto ? 1 : -1, tel_.cursore());
    if (lato != 0 && (pedale_tenuto_ == 1 || pedale_tenuto_ > 24)) fa(), tel_.scorri(lato * std::max(visti / (pedale_tenuto_ == 1 ? 8 : 60), 1));
    if (c.ingrandisci) fa(), tel_.tutto();
    // le altre sortite, il replay, la tabella
    const auto azione = [&](Che che, int a = 0) { fa(), apri_cella({{}, che, a}); };
    if (c.carrello) azione(tel_.a_confronto() ? Che::tel_togli : Che::tel_scegli, tel_.a_confronto() ? 0 : 1);
    else if (c.mfd_tasto == 4 && tel_.a_confronto()) azione(Che::tel_allinea);
    else if (c.mfd_tasto == 5 && tel_.a_confronto()) azione(Che::tel_scambia);
    else if (c.mfd_tasto == 6 && tel_.altri_radar()) azione(Che::tel_radar);
    else if (c.volo.riparti) azione(Che::tel_rivedi);
    else if (c.fine_missione) azione(Che::tel_csv);
    else if (c.conferma) azione(Che::tel_scegli, 0);
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro) {
        aggiorna();
        bool sua = false;
        for (auto q = celle_.rbegin(); q != celle_.rend() && !sua; ++q)
            if (contiene(q->r, c.clic.x, c.clic.y)) sua = true, fa(), apri_cella(Cella(*q));
        if (!sua && tel_.clic(c.clic.x, c.clic.y)) fa();
    }
    if (c.clic.tipo == ClicSchermo::Tipo::trascina && tel_.clic(c.clic.x, c.clic.y)) fa();
    if ((c.clic.tipo == ClicSchermo::Tipo::ingrandisci || c.clic.tipo == ClicSchermo::Tipo::riduci) && tel_.rotella(c.clic.x, c.clic.y, c.clic.tipo == ClicSchermo::Tipo::ingrandisci ? 1 : -1)) fa();
    return chiude_ ? Esito::chiudi : nastro_.empty() ? Esito::resta : Esito::rivedi;
}

// --- il disegno ---

void Quaderno::disegna_telemetria(Tela& t) {
    if (tel_.vuoto()) return disegna_senza_telemetria(t);
    using F = FoglioTelemetria;
    // i due nomi, ognuno col suo tratto: si toccano per cambiarli
    const auto nome = [&](int x, int i, int colore, bool tratteggio, int w, bool seconda) {
        for (int k = 0; k < 20; ++k)
            if (!tratteggio || (k & 7) < 5) t.pixel(x + k, Y_TITOLO + 8, tinta8(colore)), t.pixel(x + k, Y_TITOLO + 9, tinta8(colore));
        b10_.disegna(t, x + 28, Y_TITOLO + 4, entro(b10_, nome_telemetria(i), w - 28), tinta8(NERO));
        cella(t, {{x - 4, Y_TITOLO, w + 4, 18}, Che::tel_scegli, seconda ? 1 : 0, 0, false}, false);
        t.linea_orizzontale(x, x + W_TESTO, Y_FILO, tinta8(NERO));
    };
    nome(X_S, trova(tel_a_), ROSSO, false, W_TESTO - 140, false);
    bottone(t, {X_S + W_TESTO - 136, Y_TITOLO, 136, 16}, "INVIO: UN'ALTRA SORTITA", Che::tel_scegli, 0);
    if (tel_.a_confronto()) {
        nome(X_D, trova(tel_b_), BLU, true, W_TESTO - 124, true);
        bottone(t, {X_D + W_TESTO - 120, Y_TITOLO, 120, 16}, "C: TOGLIE IL CONFRONTO", Che::tel_togli);
    } else {
        const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(trova(tel_a_))];
        b7_.disegna(t, X_D, Y_TITOLO + 6, entro(b7_, quando_a_parole(s.f.quando ? &*s.f.quando : nullptr) + ", " + (s.f.esito ? esito_in_chiaro(*s.f.esito) : std::string("—")), W_TESTO - 152), tinta8(GRIGIO));
        t.linea_orizzontale(X_D, X_D + W_TESTO, Y_FILO, tinta8(NERO));
        bottone(t, {X_D + W_TESTO - 144, Y_TITOLO, 144, 16}, "C: CONFRONTA CON UN'ALTRA", Che::tel_scegli, 1);
    }
    for (int i = 0; i < F::N_FOGLI; ++i) bottone(t, z::linguetta_foglio(i), F::nome(static_cast<F::Foglio>(i)), Che::tel_foglio, i, 0, i == static_cast<int>(tel_.foglio()));
    bottone(t, {X_D, 72, 116, 16}, "R: RIVEDE DA QUI", Che::tel_rivedi);
    bottone(t, {X_D + 124, 72, 116, 16}, "E: SCRIVE IL .CSV", Che::tel_csv);
    bottone(t, {X_D + 248, 72, 96, 16}, "G: TUTTO IL VOLO", Che::tel_tutto);
    bottone(t, {X_D + 352, 72, 32, 16}, "−", Che::tel_zoom, -1);
    bottone(t, {X_D + 392, 72, 32, 16}, "+", Che::tel_zoom, 1);
    tel_.disegna(t, {b7_, b10_, b10i_, a14_});
    if (tel_.altri_radar()) bottone(t, z::ALTRI_RADAR, "7: GLI ALTRI RADAR", Che::tel_radar);
    if (tel_.a_confronto()) {
        bottone(t, z::ALLINEA, "5: " + tel_.da_quando(), Che::tel_allinea);
        bottone(t, z::SCAMBIA, "6: SCAMBIA", Che::tel_scambia);
    }
}

void Quaderno::disegna_senza_telemetria(Tela& t) {
    const int i = trova(tel_a_);
    titolo(t, X_S, "TELEMETRIA", i < 0 ? "" : nome_telemetria(i));
    std::vector<std::string> v;
    std::string che;
    bool si_rifa = false;
    if (i < 0) {
        const bool al_tavolo = std::any_of(archivio_.sortite.begin(), archivio_.sortite.end(), [](const SortitaArchivio& s) { return s.aperta; });
        che = al_tavolo ? "IL VOLO È ANCORA AL TAVOLO" : "ANCORA NESSUN VOLO";
        v = al_tavolo ? std::vector<std::string>{"LA TELEMETRIA SI APRE QUANDO IL RAPPORTO È CONSEGNATO."}
                      : std::vector<std::string>{"OGNI VOLO CHE FINISCE NEL LIBRETTO LASCIA ACCANTO AL SUO NASTRO UN FILE CON LA SUA TELEMETRIA. DOPO IL PRIMO, I SUOI GRAFICI SONO QUI: QUOTA, VELOCITÀ, ASSETTO, MOTORI, CHI TI HA TENUTO IN TRACCIA, LA ROTTA SULLA CARTA."};
    } else {
        const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(i)];
        si_rifa = s.f.chiave && !nastro_di(s).empty();
        che = perche_a_;
        if (si_rifa) v = {"IL NASTRO DEI COMANDI PERÒ C'È: RIGIOCANDOLO LA TELEMETRIA TORNA UGUALE, E SI METTE ACCANTO AL NASTRO. CI VUOLE DA MEZZO MINUTO A QUALCHE MINUTO, SECONDO QUANTO È LUNGO IL VOLO; SI PUÒ SMETTERE QUANDO SI VUOLE.",
                          "PRIMA DELLA VERSIONE 1.15.0 IL GIOCO NON SCRIVEVA LA TELEMETRIA: PER QUEI VOLI È NORMALE CHE MANCHI."};
        else v = {"SENZA IL NASTRO DEI COMANDI NON SI PUÒ RIFARE. NELLA SCHEDA DELLA SORTITA RESTANO I SUOI NUMERI: LÌ C'È QUELLO CHE IL LIBRETTO HA SCRITTO."};
    }
    int y = Y_CORPO + 8;
    for (const std::string& r : fogli::a_capo_punti(b10_, che, W_TESTO)) b10_.disegna(t, X_S, y, r, tinta8(ROSSO)), y += 14;
    y += 10;
    for (const std::string& p : v) {
        for (const std::string& r : fogli::a_capo_punti(b7_, p, W_TESTO)) b7_.disegna(t, X_S, y, r, tinta8(NERO)), y += 13;
        y += 7;
    }
    y += 6;
    if (si_rifa) bottone(t, {X_S, y, 208, 18}, "RIFÀ LA TELEMETRIA DAL NASTRO", Che::tel_rifai, i, 0, false, true), y += 28;
    if (!archivio_.sortite.empty()) bottone(t, {X_S, y, 208, 18}, "SCEGLIE UN'ALTRA SORTITA", Che::tel_scegli, 0, 0, false, true);
    // a destra il foglio che ci andrebbe: la strisciata in bianco
    titolo(t, X_D, "IL REGISTRATORE", "IN BIANCO");
    const Rettangolo r{X_D, Y_CORPO + 4, W_TESTO, 392};
    fogli::foglio(t, r, 14.2, fogli::Carta::millimetrata, 122, true);
    for (int k = 0; k < 4; ++k) {
        const int y0 = r.y + 24 + k * 88, y1 = y0 + 64;
        static constexpr const char* NOMI[] = {"QUOTA", "VELOCITÀ", "CARICO", "IN TRACCIA"};
        t.rettangolo_pieno(r.x + 32, y0 - 14, b7_.misura(NOMI[k]) + 8, 11, tinta8(tinta::FOGLIO + 14));
        b7_.disegna(t, r.x + 36, y0 - 12, NOMI[k], tinta8(GRIGIO));
        t.linea_verticale(r.x + 32, y0, y1, tinta8(GRIGIO)), t.linea_orizzontale(r.x + 32, r.x + r.w - 24, y1, tinta8(GRIGIO));
        // il pennino fermo
        matita(t, r.x + 33, y1 - 8, r.x + r.w - 26, y1 - 8, tinta8(tinta::MATITA_ROSSA + 2), 300 + static_cast<std::uint64_t>(k), 0.6);
    }
}

// La sortita evidenziata nell'elenco: chi, quando, com'è andata, e il profilo della quota se il file c'è
void Quaderno::disegna_anteprima(Tela& t, int i) {
    if (i < 0 || i >= static_cast<int>(archivio_.sortite.size())) return;
    const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(i)];
    const PilotaArchivio& p = archivio_.piloti[static_cast<std::size_t>(s.pilota)];
    int y = 256;
    sezione(t, X_S, y, W_TESTO, "QUELLA EVIDENZIATA"), y += 18;
    b10_.disegna(t, X_S, y, entro(b10_, std::to_string(s.posto) + ", " + nome_missione(s.f), W_TESTO - 100), tinta8(NERO));
    if (!s.aperta) b10_.disegna(t, X_S + W_TESTO, y, s.f.esito ? esito_in_chiaro(*s.f.esito) : "—", tinta8(NERO), Allinea::destra);
    y += 15;
    b7_.disegna(t, X_S, y, entro(b7_, "LIBRETTO " + p.numero + (p.nome.empty() ? "" : ", " + p.nome) + " · " + quando_a_parole(s.f.quando ? &*s.f.quando : nullptr), W_TESTO), tinta8(GRIGIO)), y += 16;
    const Rettangolo r{X_S + 32, y + 12, W_TESTO - 33, 144};
    std::string perche;
    const auto q = telemetria_di(i, &perche);
    if (!q || q->campioni() < 2) {
        fogli::foglio(t, {X_S, y, W_TESTO, r.h + 28}, 7.3, fogli::Carta::millimetrata, 121);
        t.rettangolo_pieno(X_S + 40, y + 76, W_TESTO - 80, 16, tinta8(tinta::FOGLIO + 14));
        b7_.disegna(t, X_S + W_TESTO / 2, y + 81, q ? "UN VOLO DI UN SOLO ISTANTE" : entro(b7_, perche, W_TESTO - 88), tinta8(GRIGIO), Allinea::centro);
        return;
    }
    std::vector<double> quota, suolo;
    for (int k = 0; k < q->campioni(); ++k) {
        const double z = q->valore(CampoTel::quota, k).value_or(std::nan(""));
        quota.push_back(z), suolo.push_back(z - q->valore(CampoTel::sul_suolo, k).value_or(std::nan("")));
    }
    const grafici::Asse a{r.x, r.w, 0.0, static_cast<double>(q->campioni() - 1)};
    grafici::Estremi e = grafici::estremi(quota, a.u0, a.u1);
    e.unisci(grafici::estremi(suolo, a.u0, a.u1));
    const grafici::Scala scala = grafici::scala_tonda(e, 5, 100.0);
    const int passo = grafici::passo_del_tempo(a, b7_, 0.0);
    b7_.disegna(t, r.x + 4, y + 2, "QUOTA SUL MARE, METRI · SOTTO, IL SUOLO", tinta8(NERO));
    grafici::riquadro(t, b7_, r, a, scala, 0, 0.0, passo);
    grafici::suolo(t, r, a, scala, suolo);
    grafici::curva(t, r, a, scala, {&quota, 0, tinta8(ROSSO), false, 0.0});
    grafici::tempi(t, b7_, a, r.y + r.h, 0.0, passo, tinta8(NERO));
}

void Quaderno::disegna_scelta(Tela& t) {
    Luogo& l = luogo();
    const bool seconda = l.pagina == 1;
    titolo(t, X_S, seconda ? "CON QUALE CONFRONTARLA" : "QUALE SORTITA GUARDARE");
    int y = Y_CORPO - 8;
    const auto scrivi = [&](const std::string& s, int colore) {
        for (const std::string& r : fogli::a_capo_punti(b7_, s, W_TESTO)) b7_.disegna(t, X_S, y, r, tinta8(colore)), y += 13;
        y += 7;
    };
    if (seconda) {
        scrivi("SI GUARDA: " + nome_telemetria(trova(tel_a_)), NERO);
        scrivi("IN CIMA CI SONO LE SORTITE DELLA STESSA MISSIONE, POI LE ALTRE. LE DUE SI ALLINEANO AL DECOLLO, O ALL'INIZIO SE SI COMINCIA GIÀ IN VOLO; COL 5 SI SCEGLIE UN ALTRO MOMENTO CHE HANNO TUTTE E DUE: IL CONFINE, IL PRIMO SGANCIO, LA PRIMA TRACCIA, IL RITORNO A TERRA.", NERO);
    } else {
        scrivi("PRIMA LE SORTITE DEL LIBRETTO CHE SI GUARDA, DALLA PIÙ RECENTE; POI QUELLE DEGLI ALTRI PILOTI DI QUESTO COMPUTER.", NERO);
    }
    sezione(t, X_S, y + 4, W_TESTO, "CHE COSA VUOL DIRE L'ULTIMA COLONNA"), y += 22;
    static constexpr const char* VOCI[][2] = {{"C'È", "IL SUO FILE DI TELEMETRIA È ACCANTO AL NASTRO: SI APRE SUBITO"}, {"DAL NASTRO", "NON C'È, MA SI RIFÀ RIGIOCANDO IL NASTRO: SCEGLIENDOLA SI COMINCIA"},
                                              {"NO", "NON C'È PIÙ NEMMENO IL NASTRO"}, {"AL TAVOLO", "IL RAPPORTO NON È ANCORA CONSEGNATO"}};
    for (const auto& q : VOCI) b7_.disegna(t, X_S, y, q[0], tinta8(NERO)), b7_.disegna(t, X_S + 76, y, q[1], tinta8(GRIGIO)), y += 14;
    if (luogo().scelto.che == Che::tel_sortita) disegna_anteprima(t, luogo().scelto.a);
    const std::vector<int> v = da_scegliere();
    constexpr int VISTE = 23, ALTA = 18;
    const int tutte = static_cast<int>(v.size());
    l.cima[0] = std::clamp(l.cima[0], 0, std::max(tutte - VISTE, 0));
    titolo(t, X_D, "LE SORTITE", std::to_string(tutte) + (tutte == 1 ? " SORTITA" : " SORTITE"));
    static constexpr const char* TESTE[] = {"№", "DATA", "MISSIONE", "DURATA"};
    constexpr int COL[] = {0, 56, 108, 348};
    for (int c = 0; c < 4; ++c) b7_.disegna(t, X_D + COL[c], 72, TESTE[c], tinta8(GRIGIO), c == 3 ? Allinea::destra : Allinea::sinistra);
    b7_.disegna(t, X_D + W_TESTO, 72, "TELEMETRIA", tinta8(GRIGIO), Allinea::destra);
    t.linea_orizzontale(X_D, X_D + W_TESTO, 82, tinta8(NERO));
    const int a = trova(tel_a_);
    for (int k = 0, yy = 84; k < VISTE && l.cima[0] + k < tutte; ++k, yy += ALTA) {
        const int i = v[static_cast<std::size_t>(l.cima[0] + k)];
        const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(i)];
        t.linea_orizzontale(X_D, X_D + W_TESTO, yy + ALTA - 1, tinta8(tinta::FOGLIO + 9));
        cella(t, {{X_D - 6, yy, W_TESTO + 12, ALTA}, Che::tel_sortita, i, 0, true, 0, l.cima[0] + k, tutte});
        std::error_code e;
        const std::string nastro = accanto(s);
        const bool c_e = !nastro.empty() && std::filesystem::is_regular_file(file_tel(nastro), e);
        const char* stato = s.aperta ? "AL TAVOLO" : c_e ? "C'È" : nastro_di(s).empty() ? "NO" : "DAL NASTRO";
        const bool stessa = seconda && a >= 0 && s.f.missione == archivio_.sortite[static_cast<std::size_t>(a)].f.missione;
        b7_.disegna(t, X_D, yy + 6, (archivio_.piloti.size() > 1 ? archivio_.piloti[static_cast<std::size_t>(s.pilota)].numero + "/" : "") + std::to_string(s.posto), tinta8(GRIGIO));
        b7_.disegna(t, X_D + COL[1], yy + 6, giorno(s.f), tinta8(GRIGIO));
        b7_.disegna(t, X_D + COL[2], yy + 6, entro(b7_, nome_missione(s.f), 190), tinta8(stessa ? ROSSO : NERO));
        b7_.disegna(t, X_D + COL[3], yy + 6, s.f.durata_s ? in_unita(static_cast<double>(*s.f.durata_s), Unita::tempo) : "—", tinta8(NERO), Allinea::destra);
        b7_.disegna(t, X_D + W_TESTO, yy + 6, stato, tinta8(c_e && !s.aperta ? NERO : GRIGIO), Allinea::destra);
    }
    barra_di_scorrimento(t, X_D + W_TESTO + 8, 84, VISTE * ALTA, l.cima[0], VISTE, tutte);
    if (tutte == 0) b7_.disegna(t, X_D + W_TESTO / 2, 140, seconda ? "NON CE N'È UN'ALTRA" : "NESSUNA SORTITA", tinta8(GRIGIO), Allinea::centro);
}

// Il biglietto con la barra, posato sul libro
void Quaderno::disegna_rifacimento(Tela& t) {
    constexpr Rettangolo F = in(TELA, 292, 188, 376, 144);
    fogli::foglio(t, F, 13.6, fogli::Carta::cartoncino, 123, true);
    t.cornice(F.x + 4, F.y + 4, F.w - 8, F.h - 8, tinta8(tinta::FOGLIO + 7));
    a14_.disegna(t, mezzo_x(F), F.y + 14, "SI RIGIOCA IL NASTRO", tinta8(NERO), Allinea::centro);
    b7_.disegna(t, mezzo_x(F), F.y + 38, entro(b7_, nome_telemetria(trova(rifa_->quale)), F.w - 40), tinta8(GRIGIO), Allinea::centro);
    const Rettangolo b = in(F, 28, 60, 320, 16);
    t.rettangolo_pieno(b.x, b.y, b.w, b.h, tinta8(tinta::FOGLIO + 15));
    const int pieno = static_cast<int>(rifa_->parte * (b.w - 2));
    for (int y = b.y + 1; y < fondo(b) - 1; ++y)
        for (int x = b.x + 1; x < b.x + 1 + pieno; ++x) t.pixel(x, y, fogli::sfuma(x, y, tinta::MATITA_ROSSA, 1.4 - 0.9 * (b.y + b.h - y) / b.h, 0, 2));
    for (int k = 1; k < 10; ++k) t.linea_verticale(b.x + b.w * k / 10, fondo(b) - 4, fondo(b) - 1, tinta8(GRIGIO));
    t.cornice(b.x, b.y, b.w, b.h, tinta8(NERO));
    b7_.disegna(t, mezzo_x(F), F.y + 84, std::to_string(static_cast<int>(rifa_->parte * 100.0)) + " %", tinta8(NERO), Allinea::centro);
    bottone(t, in(F, 120, 108, 136, 16), "ESC: SMETTE", Che::tel_smetti);
}

}  // namespace prizrak
