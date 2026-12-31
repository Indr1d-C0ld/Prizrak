// Il quaderno del pilota nella scena della missione (nodo 120; docs/17_progetto_obiettivi_e_statistiche.md §3): da dove si apre e dove si torna, i cartoncini al
// debriefing, gli obiettivi ancora possibili sulla pausa, il segno in volo. Il quaderno è in quaderno.hpp; ScenaMissione in scena_missione.hpp.
//
// Niente di qui entra nella simulazione, nel nastro o nell'impronta: si legge il volo, e si disegna sopra.

#include <algorithm>
#include <cstdio>
#include <exception>

#include "fogli.hpp"
#include "miscelatore.hpp"
#include "quaderno.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "segno_volo.hpp"

namespace prizrak {

namespace {

constexpr int CARTONCINO_PASSI = 300;   // cinque secondi l'uno
constexpr int CARTONCINI = 3;           // e poi «e altri N»

const Spille* spille_del_gioco(const std::string& dati) {
    static thread_local std::pair<std::string, std::unique_ptr<Spille>> s;
    if (s.first != dati) {
        s.first = dati, s.second.reset();
        try {
            s.second = std::make_unique<Spille>(Spille::carica(dati + "/stile/spille.bin"));
        } catch (const std::exception& e) {
            std::fprintf(stderr, "prizrak: spille: %s\n", e.what());   // i cartoncini restano, senza disegno
        }
    }
    return s.second.get();
}

}  // namespace

// Al tavolo aperto non si dice niente di quel volo: né l'esito, né gli obiettivi
bool ScenaMissione::volo_al_tavolo() const { return missione_ && giudizio_aperto() && !tavolo_.chiuso && !giudizio_fermo_; }

Quaderno& ScenaMissione::quaderno() {
    if (!quaderno_) quaderno_ = std::make_unique<Quaderno>(dati_, catalogo_obiettivi(), legno_);
    return *quaderno_;
}

void ScenaMissione::quaderno_senza_attese() { quaderno().grafici().subito(true); }

void ScenaMissione::apri_quaderno(Fase da) {
    Quaderno::Contesto c;
    c.cartella = cartella_libretti();
    c.in_uso = c.cartella.empty() ? std::string{} : libretto_in_uso(c.cartella, opzioni_.libretto);
    // un volo appena finito è di chi ha volato, anche se intanto si è cambiato libretto
    if (da == Fase::debriefing) c.del_volo = numero_libretto_;
    if (da == Fase::debriefing && volo_al_tavolo() && fatti_sortita_.chiave) c.aperta = *fatti_sortita_.chiave;
    c.missioni = cartella_missioni();
    c.teatro = &stato_;
    if (volo_) c.terreno = &volo_->terreno(), c.luoghi = &volo_->luoghi(), c.confine = &raccolta_tel_.confine().linea;   // la carta della rotta
    c.servizi = servizi_;
    c.scegli = [this](const std::string& numero) {
        opzioni_.libretto = numero;
        if (!cartella_replay_.empty() && !Opzioni::scrivi_libretto(cartella_replay_ + "/opzioni.txt", numero)) std::fprintf(stderr, "prizrak: non riesco a scrivere il libretto in uso nelle opzioni\n");
    };
    quaderno().apri(std::move(c));
    torna_da_quaderno_ = da;
    fase_ = Fase::quaderno;
}

void ScenaMissione::passo_quaderno(const ComandiBanco& c) {
    const Quaderno::Esito esito = quaderno().passo(c);
    if (!quaderno().rifacendo()) rifacimento_.reset();   // smesso, o chiuso
    switch (esito) {
        case Quaderno::Esito::resta: break;
        case Quaderno::Esito::chiudi:
            quaderno().lascia();
            rifacimento_.reset();
            fase_ = torna_da_quaderno_;
            break;
        case Quaderno::Esito::rifai:
            // 1.15.0: il nastro si rigioca in disparte, come all'apertura di un replay, un pezzo a ogni passo
            try {
                rifacimento_ = std::make_unique<ScenaReplay>(dati_, RegistroComandi::carica(quaderno().nastro_da_rivedere()), regolazioni_);
            } catch (const std::exception& e) {
                rifacimento_.reset();
                quaderno().rifatta(std::nullopt, fogli::maiuscole(e.what()));
            }
            return;
        case Quaderno::Esito::rivedi:
            try {
                replay_ = std::make_unique<ScenaReplay>(dati_, RegistroComandi::carica(quaderno().nastro_da_rivedere()), regolazioni_);
                replay_->salva_replay_in(cartella_replay_);
                replay_->parti_da(quaderno().passo_da_rivedere());   // 1.15.0: dall'istante del cursore
                replay_dal_quaderno_ = true;
                fase_ = Fase::replay;
            } catch (const std::exception& e) {
                replay_.reset();
                quaderno().messaggio("IL NASTRO NON SI RIVEDE: " + fogli::maiuscole(e.what()));
            }
            break;
    }
    if (!rifacimento_) return;
    rifacimento_->passo({}, 1.0 / 60.0);
    if (rifacimento_->stato() == ScenaReplay::Stato::analisi) return quaderno().avanzamento(rifacimento_->analizzato());
    // un nastro che diverge racconta un altro volo: non se ne prende niente. Di un'altra versione va bene, se torna passo per passo
    if (rifacimento_->telemetria()) quaderno().rifatta(rifacimento_->telemetria());
    else quaderno().rifatta(std::nullopt, rifacimento_->divergenza() ? "IL NASTRO NON TORNA COM'ERA, DIVERGE A " + in_unita(*rifacimento_->divergenza(), Unita::tempo) : std::string("IL NASTRO È VUOTO"));
    rifacimento_.reset();
}

void ScenaMissione::chiudi_replay() {
    replay_.reset();
    fase_ = replay_dal_quaderno_ ? Fase::quaderno : Fase::debriefing;
    if (replay_dal_quaderno_) quaderno().rileggi();   // un volo ripreso dal nastro ha scritto la sua riga
    replay_dal_quaderno_ = false;
}

// --- i cartoncini ---

void ScenaMissione::passo_cartoncini(const ComandiBanco& c) {
    if (!nel_libretto_) return;
    if (!volo_al_tavolo() && opzioni_.cartoncini && !obiettivi_presi_.empty()) {
        if (cartoncini_passi_ == 0) ++fruscii_;   // la carta che si posa, una volta
        ++cartoncini_passi_;
    }
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro && pagina_d_ == 0 && contiene(foglio_debriefing::POSTO_QUADERNO, c.clic.x, c.clic.y)) {
        const std::string id = cartoncino_in_vista();
        apri_quaderno(Fase::debriefing);
        if (!id.empty()) quaderno().apri_obiettivo(id);
    }
}

int ScenaMissione::cartoncino_di_adesso() const {
    if (volo_al_tavolo() || !opzioni_.cartoncini || obiettivi_presi_.empty()) return -1;
    const int n = static_cast<int>(obiettivi_presi_.size()), quanti = n > CARTONCINI ? CARTONCINI + 1 : n;
    return cartoncini_passi_ / CARTONCINO_PASSI % quanti;
}

std::string ScenaMissione::cartoncino_in_vista() const {
    const int k = cartoncino_di_adesso();
    const std::string* id = k < 0 ? nullptr : obiettivi_presi_[static_cast<std::size_t>(k)].testo("obiettivo");
    return id ? *id : std::string{};
}

void ScenaMissione::disegna_cartoncini(Tela& t) {
    if (!nel_libretto_) return;
    const Rettangolo& r = foglio_debriefing::POSTO_QUADERNO;
    const int k = cartoncino_di_adesso(), n = static_cast<int>(obiettivi_presi_.size());
    const auto nero = fogli::tinta8(tinta::S_NERO), grigio = fogli::tinta8(tinta::GRAFITE + 1);
    if (k >= 0 && catalogo_obiettivi()) {
        // la pila: sotto, gli altri appena spostati
        for (int i = std::min(n - 1 - k, 2); i > 0; --i) fogli::foglio(t, in(r, 2 * i, 2 * i, r.w - 4, r.h - 4), 12.4 - i, fogli::Carta::cartoncino, 130 + static_cast<std::uint64_t>(i));
        const Rettangolo f = in(r, 0, 0, r.w - 4, r.h - 4);
        fogli::foglio(t, f, 13.8, fogli::Carta::cartoncino, 130);
        t.cornice(f.x + 3, f.y + 3, f.w - 6, f.h - 6, fogli::tinta8(tinta::FOGLIO + 7));
        if (k == CARTONCINI) {
            a14_.disegna(t, mezzo_x(f), f.y + 34, "E ALTRI " + std::to_string(n - CARTONCINI), nero, Allinea::centro);
            b7_.disegna(t, mezzo_x(f), f.y + 60, "SONO TUTTI", grigio, Allinea::centro), b7_.disegna(t, mezzo_x(f), f.y + 71, "NEL LIBRETTO: L", grigio, Allinea::centro);
            return;
        }
        const RigaLibretto& riga = obiettivi_presi_[static_cast<std::size_t>(k)];
        const std::string* id = riga.testo("obiettivo");
        const Obiettivo* o = id ? catalogo_->trova(*id) : nullptr;
        if (!o) return;
        const int grado = std::clamp(static_cast<int>(riga.numero("grado").value_or(1.0)), 1, 3);
        if (const Spille* s = spille_del_gioco(dati_))
            if (const Spille::Immagine* pix = s->spilla(o->id, o->serie ? grado : 0)) Spille::posa(t, f.x + 8, f.y + 8, *pix, Spille::LATO, tinta::FOGLIO + 7);
        static constexpr const char* GRADI[] = {"BRONZO", "ARGENTO", "ORO"};
        int y = f.y + 10;
        std::vector<std::string> nome = fogli::a_capo_punti(b7_, fogli::maiuscole(o->nome), f.w - 70);
        for (const std::string& q : nome) b7_.disegna(t, f.x + 62, y, q, nero), y += 10;
        b7_.disegna(t, f.x + 62, y + 2, o->serie ? GRADI[grado - 1] : "PRESO", fogli::tinta8(tinta::MATITA_ROSSA + 1));
        std::vector<std::string> testo = fogli::a_capo_punti(b7_, fogli::maiuscole(o->testo), f.w - 14);
        constexpr std::size_t RIGHE = 5;
        if (testo.size() > RIGHE) testo.resize(RIGHE), testo.back() = fogli::entro(b7_, testo.back() + "...", f.w - 14);
        y = std::max(f.y + 60, y + 14);
        for (const std::string& q : testo) b7_.disegna(t, f.x + 7, y, q, nero), y += 10;
        return;
    }
    // niente di nuovo, o non ancora: il quaderno chiuso sul tavolo, con la riga di questo volo
    const Rettangolo q = in(r, 16, 0, 104, 88);
    fogli::ombra(t, q, 4);
    if (spia_scritte) spia_scritte->posa(q.x, q.y, q.w, q.h);
    for (int y = q.y; y < fondo(q); ++y)
        for (int x = q.x; x < destra(q); ++x) {
            const bool dorso = x < q.x + 10, luce = x == q.x || y == q.y, scuro = x == destra(q) - 1 || y == fondo(q) - 1 || x == q.x + 10;
            const double v = 1.4 + 0.6 * ((x + y) % 3 == 0) - (dorso ? 0.7 : 0.0) + (luce ? 1.5 : scuro ? -1.2 : 0.0) - 0.6 * (y - q.y) / q.h;
            t.pixel(x, y, fogli::sfuma(x, y, fogli::SMALTO_BLU, v, 0, 4));
        }
    for (int y = q.y + 4; y < fondo(q) - 3; ++y) t.pixel(destra(q), y, fogli::tinta8(tinta::FOGLIO + (y % 3 ? 12 : 7)));   // il taglio delle pagine
    const Rettangolo e = in(q, 18, 14, 78, 42);
    fogli::foglio(t, e, 13.2, fogli::Carta::liscia, 131, true);
    t.cornice(e.x + 2, e.y + 2, e.w - 4, e.h - 4, fogli::tinta8(tinta::MATITA_ROSSA + 2));
    b7_.disegna(t, mezzo_x(e), e.y + 9, "ЛЁТНАЯ", nero, Allinea::centro), b7_.disegna(t, mezzo_x(e), e.y + 20, "КНИЖКА", nero, Allinea::centro);
    b7_.disegna(t, mezzo_x(e), e.y + 31, "№ " + numero_libretto_, grigio, Allinea::centro);
    const Rettangolo s = in(r, 0, 96, r.w, 24);
    fogli::foglio(t, s, 12.6, fogli::Carta::cartoncino, 132);
    if (volo_al_tavolo()) {
        b7_.disegna(t, mezzo_x(s), s.y + 4, "LA RIGA È SCRITTA.", nero, Allinea::centro), b7_.disegna(t, mezzo_x(s), s.y + 14, "IL RESTO DOPO IL TAVOLO", grigio, Allinea::centro);
        return;
    }
    const std::string quanto = fatti_sortita_.durata_s ? in_unita(static_cast<double>(*fatti_sortita_.durata_s), Unita::tempo) + " DI VOLO" : "VOLO SCRITTO";
    b7_.disegna(t, mezzo_x(s), s.y + 4, quanto, nero, Allinea::centro);
    b7_.disegna(t, mezzo_x(s), s.y + 14, obiettivi_presi_.empty() ? "NESSUN OBIETTIVO NUOVO" : n == 1 ? "1 OBIETTIVO NUOVO" : std::to_string(n) + " OBIETTIVI NUOVI", grigio, Allinea::centro);
}

std::string ScenaMissione::richiamo_libretto() const {
    if (!nel_libretto_) return {};
    const int n = volo_al_tavolo() || !opzioni_.cartoncini ? 0 : static_cast<int>(obiettivi_presi_.size());
    return n == 0 ? std::string("L: LIBRETTO") : (n == 1 ? std::string("1 OBIETTIVO NUOVO") : std::to_string(n) + " OBIETTIVI NUOVI") + ", L: LIBRETTO";
}

// Il fruscio delle pagine e dei cartoncini. Nella famiglia degli effetti, e solo a terra
void ScenaMissione::suoni_di_carta(StatoSuoni& s) {
    if (quaderno_) fruscii_ += quaderno_->fruscii();
    if (fruscii_ > 0 && fase_ != Fase::volo) s.eventi.push_back({"fruscio", 0.55, 0.96 + 0.02 * static_cast<double>(passi_ % 5)});
    fruscii_ = 0;
}

// --- in volo ---

// Com'era il libretto al decollo: si legge la prima volta che serve, e il volo in corso non lo cambia
const std::vector<PossibileInVolo>* ScenaMissione::possibili_adesso() {
    if (cartella_replay_.empty() || ripreso_ || !missione_ || !volo_ || volo_->regole().avviso().size() || !catalogo_obiettivi()) return nullptr;
    if (!prima_del_volo_) {
        const Libretto l = numero_libretto_.empty() ? Libretto{} : Libretto::leggi(file_del_libretto(cartella_libretti(), numero_libretto_));
        prima_del_volo_ = std::make_unique<Valutazione>(valuta(*catalogo_, l));
    }
    possibili_ = possibili_in_volo(*catalogo_, *prima_del_volo_, fatti_del_pilota());
    return &possibili_;
}

void ScenaMissione::passo_segno() {
    if (!opzioni_.segno_in_volo || !segno_ || cartella_replay_.empty() || ripreso_ || missione_->finita() || missione_->telemetria().empty()) return;
    const CampioneVolo& q = missione_->telemetria().back();
    segno_->passo(volo_->allarme_in_cabina(), static_cast<double>(q.z - q.suolo));
    if (++segno_passi_ % 120 == 1)
        if (const auto* p = possibili_adesso()) segno_->valuta(*p);
}

void ScenaMissione::segno_da_capo() {
    prima_del_volo_.reset(), possibili_.clear();
    segno_ = std::make_unique<SegnoInVolo>();
    segno_passi_ = cartoncini_passi_ = 0;
}

const PossibileInVolo* ScenaMissione::segno_in_vista() const { return opzioni_.segno_in_volo && catalogo_ && segno_ ? segno_->in_vista() : nullptr; }

void ScenaMissione::disegna_segno(Tela& t) {
    const PossibileInVolo* p = segno_in_vista();
    if (!p) return;
    const Obiettivo& o = catalogo_->obiettivi[static_cast<std::size_t>(p->obiettivo)];
    constexpr Rettangolo R = in(TELA, 804, 8, 146, 26);
    constexpr int NERI = blocco::NERI;
    if (spia_scritte) spia_scritte->posa(R.x, R.y, R.w, R.h);
    for (int y = R.y; y < fondo(R); ++y)
        for (int x = R.x; x < destra(R); ++x) t.pixel(x, y, fogli::tinta8(NERI + (BAYER4[y & 3][x & 3] < 6 ? 2 : 1)));
    t.cornice(R.x, R.y, R.w, R.h, fogli::tinta8(NERI + 4));
    // solo la forma della spilla, ridotta a un terzo: i metalli in volo non ci sono
    if (const Spille* s = spille_del_gioco(dati_))
        if (const Spille::Immagine* pix = s->spilla(o.id, o.serie ? p->grado + 1 : 0)) {
            const auto dentro = [&](int x, int y) { return x >= 0 && y >= 0 && x < 16 && y < 16 && (*pix)[static_cast<std::size_t>((y * 3 + 1) * Spille::LATO + x * 3 + 1)] != Spille::NIENTE; };
            for (int y = 0; y < 16; ++y)
                for (int x = 0; x < 16; ++x)
                    if (dentro(x, y)) t.pixel(R.x + 5 + x, R.y + 5 + y, fogli::tinta8(dentro(x - 1, y) && dentro(x + 1, y) && dentro(x, y - 1) && dentro(x, y + 1) ? NERI : NERI + 7));
        }
    b7_.disegna(t, R.x + 27, R.y + 5, fogli::entro(b7_, fogli::maiuscole(o.nome), R.w - 31), fogli::tinta8(NERI + 7));
    b7_.disegna(t, R.x + 27, R.y + 15, p->riuscita ? "SE RIESCE COSÌ" : "SE FINISCE COSÌ", fogli::tinta8(NERI + 6));
}

// Sotto la lastra della pausa: i più vicini che questo volo può ancora dare
void ScenaMissione::disegna_possibili(Tela& t) {
    const std::vector<PossibileInVolo>* p = possibili_adesso();
    if (!p || p->empty()) return;
    constexpr int NERI = blocco::NERI, AMBRA = blocco::AMBRA;
    const Rettangolo& r = pausa::OBIETTIVI;
    if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
    for (int y = r.y; y < fondo(r); ++y)
        for (int x = r.x; x < destra(r); ++x) t.pixel(x, y, fogli::sfuma(x, y, NERI, 1.5 - 0.9 * (y - r.y) / r.h, 0, 2));
    t.cornice(r.x, r.y, r.w, r.h, fogli::tinta8(NERI + 4));
    b7_.disegna(t, r.x + 12, r.y + 8, "OBIETTIVI ANCORA POSSIBILI IN QUESTO VOLO", fogli::tinta8(AMBRA + 6));
    b7_.disegna(t, destra(r) - 12, r.y + 8, "PER QUEL CHE SAI", fogli::tinta8(NERI + 5), Allinea::destra);
    int y = r.y + 22;
    for (std::size_t i = 0; i < p->size() && i < 5; ++i, y += 12) {
        const PossibileInVolo& q = (*p)[i];
        const Obiettivo& o = catalogo_->obiettivi[static_cast<std::size_t>(q.obiettivo)];
        b7_.disegna(t, r.x + 12, y, fogli::entro(b7_, fogli::maiuscole(o.nome), 156), fogli::tinta8(NERI + 7));
        const std::string che = q.manca.empty() ? (q.riuscita ? "COSÌ, SE RIESCE" : "COSÌ VA BENE") : condizione_in_chiaro(q.manca);
        b7_.disegna(t, destra(r) - 12, y, fogli::entro(b7_, che, 240), fogli::tinta8(q.manca.empty() ? AMBRA + 5 : NERI + 6), Allinea::destra);
    }
}

}  // namespace prizrak
