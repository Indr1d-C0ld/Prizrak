// Il libretto del pilota nella scena della missione (nodo 117; docs/17_progetto_obiettivi_e_statistiche.md §2): che cosa si raccoglie alla fine del volo, quando si
// scrive la riga, la rettifica del tavolo luminoso, e il volo chiuso con la finestra. Dalla 1.10.0 (nodo 118) anche gli obiettivi presi, con le righe `O`.
// ScenaMissione è in scena_missione.hpp.
//
// Si scrive solo con la cartella dei replay, cioè solo nel gioco in finestra: prove, istantanee e nastri rivisti non la impostano (docs/17 §2.4).

#include "scena_missione.hpp"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <exception>
#include <filesystem>

#include "scena_replay.hpp"
#include "segno_volo.hpp"

namespace prizrak {

void ScenaMissione::raccogli_libretto(const std::optional<FattiVolo>& fatti) {
    const auto& testa = registro_.testa;
    fatti_sortita_ = raccogli(chiave_sortita(testa.impronta_finale, registro_.passi(), testa.seme, testa.missione), fatti ? &*fatti : nullptr);
}

FattiSortita ScenaMissione::raccogli(const std::string& chiave, const FattiVolo* fatti, std::optional<Negabilita> adesso) const {
    const auto& testa = registro_.testa;
    ContestoSortita c;
    c.versione = PRIZRAK_VERSIONE;
    c.missione = testa.missione;
    c.chiave = chiave;
    if (missione_->addestramento()) c.genere = missione_->esercizio().libero() ? "libero" : "esercizio";
    else if (testa.missione.rfind("rapida_", 0) == 0) c.genere = "veloce";
    else c.genere = testa.testo_missione.empty() ? "missione" : "editor";
    c.ripreso = ripreso_;
    c.conflitto = conflitto_acceso(), c.qualita = qualita_accesa();
    c.gradino = gradino_del_volo();
    c.visti = visti_del_volo();
    c.fatti = fatti, c.negabilita = adesso;
    if (volo_->regole().tavolo_108 && materiale_del_volo() && !missione_->addestramento()) c.tavolo = &tavolo_;
    return raccogli_sortita(*missione_, *volo_, conta_, c);
}

FattiSortita ScenaMissione::fatti_adesso() const {
    if (!missione_ || fase_ == Fase::debriefing) return fatti_sortita_;
    std::optional<FattiVolo> fatti;
    if (voto_acceso()) fatti = raccogli_fatti(*missione_, *volo_, gradino_del_volo(), std::max(stato_.tensione, pavimento_del_volo()));
    return raccogli({}, fatti ? &*fatti : nullptr, volo_->esito_prove().negabilita);
}

// Per la pausa e il segno, che li chiedono di continuo. Il giudizio (raccogli_fatti) rifà la firma di tutto il volo e a mezz'ora costa secondi: ne vengono
// solo campi che in volo non si sanno, e che qui si tolgono comunque
FattiSortita ScenaMissione::fatti_del_pilota() const { return missione_ ? solo_noti(raccogli({}, nullptr, volo_->esito_prove().negabilita)) : FattiSortita{}; }

// Il libretto si fissa al decollo (e quando si riprende un nastro in mano): cambiarlo dopo vale dal volo dopo
void ScenaMissione::fissa_libretto() { segno_da_capo(), numero_libretto_ = cartella_replay_.empty() ? std::string{} : libretto_in_uso(cartella_libretti(), opzioni_.libretto); }

void ScenaMissione::scrivi_libretto(const std::string& quando) {
    nel_libretto_ = false;
    if (cartella_replay_.empty()) return;
    if (!quando.empty()) fatti_sortita_.quando = quando;
    if (!ultimo_replay_.empty()) fatti_sortita_.nastro = std::filesystem::path(ultimo_replay_).filename().string();   // il nome, mai la cartella
    std::string perche;
    try {
        const EsitoScrittura e = sortita_in_cartella(cartella_libretti(), numero_libretto_, in_riga(fatti_sortita_), &perche);
        if (e == EsitoScrittura::scritta) std::printf("libretto: %s\n", file_del_libretto(cartella_libretti(), numero_libretto_).c_str());
        nel_libretto_ = e == EsitoScrittura::scritta || e == EsitoScrittura::gia_c_e;
    } catch (const std::exception& e) {
        perche = e.what();
    }
    if (!perche.empty()) std::fprintf(stderr, "prizrak: libretto: %s\n", perche.c_str());   // il debriefing si apre lo stesso
}

// --- 1.15.0 (nodo 121): la telemetria ---

TelemetriaVolo ScenaMissione::telemetria_adesso() const {
    const auto& testa = registro_.testa;
    return raccolta_tel_.finita(testa.impronta_finale, registro_.passi(), testa.seme, testa.missione, passo_volo_s_);
}

// Dopo il nastro e la riga, e solo accanto al nastro: senza nastro non ce n'è. Non riuscirci non toglie niente: si rifà quando serve
void ScenaMissione::scrivi_telemetria() {
    if (!scrive_tel_ || ultimo_replay_.empty()) return;
    std::string perche;
    try {
        const TelemetriaVolo t = telemetria_adesso();
        if (t.vuota()) return;
        const std::string f = file_tel(ultimo_replay_);
        if (salva_tel(t, f, &perche)) ultimo_tel_ = f, std::printf("telemetria: %s\n", f.c_str());
    } catch (const std::exception& e) {
        perche = e.what();
    }
    if (!perche.empty()) std::fprintf(stderr, "prizrak: telemetria: %s\n", perche.c_str());
}

void ScenaMissione::rettifica_libretto() {
    if (!nel_libretto_ || !missione_) return;
    FattiSortita f;
    f.chiave = fatti_sortita_.chiave;
    raccogli_tavolo(f, *missione_, volo_->regole().tavolo_108 && materiale_del_volo() ? &tavolo_ : nullptr);
    std::string perche;
    try {
        rettifica_in_cartella(cartella_libretti(), in_riga(f, "V"), &perche);   // scrive solo quel che è cambiato, e niente se è tutto come prima
    } catch (const std::exception& e) {
        perche = e.what();
    }
    if (!perche.empty()) std::fprintf(stderr, "prizrak: libretto: %s\n", perche.c_str());
}

// --- 1.10.0 (nodo 118): gli obiettivi ---

const Catalogo* ScenaMissione::catalogo_obiettivi() {
    if (!catalogo_provato_) {
        catalogo_provato_ = true;
        try {
            catalogo_ = std::make_unique<const Catalogo>(Catalogo::carica(dati_ + "/obiettivi"));
        } catch (const std::exception& e) {
            std::fprintf(stderr, "prizrak: obiettivi: %s\n", e.what());   // si vola lo stesso, senza obiettivi
        }
    }
    return catalogo_.get();
}

bool ScenaMissione::giudizio_aperto() const {
    return missione_ && volo_->regole().tavolo_108 && !missione_->addestramento() && materiale_del_volo();
}

void ScenaMissione::segna_obiettivi(bool fermo) {
    if (!nel_libretto_ || ripreso_ || giudizio_fermo_ || !fatti_sortita_.chiave) return;
    const Catalogo* c = catalogo_obiettivi();
    if (!c) return;
    std::string perche;
    try {
        const std::string file = file_del_libretto(cartella_libretti(), numero_libretto_);
        const Libretto l = Libretto::leggi(file);
        obiettivi_presi_ = valuta(*c, l).nuove;
        // aperto: si scrivono solo quelli dei voli di prima, se ne mancano (un libretto della 1.9.0, un gioco finito male)
        const std::vector<RigaLibretto> sicuri = fermo ? obiettivi_presi_ : valuta(*c, l, *fatti_sortita_.chiave).nuove;
        const EsitoScrittura e = sicuri.empty() ? EsitoScrittura::gia_c_e : aggiungi_obiettivi(file, sicuri, &perche);
        giudizio_fermo_ = fermo && (e == EsitoScrittura::scritta || e == EsitoScrittura::gia_c_e);
    } catch (const std::exception& e) {
        perche = e.what();
    }
    if (!perche.empty()) std::fprintf(stderr, "prizrak: obiettivi: %s\n", perche.c_str());   // il debriefing resta aperto
}

bool ScenaMissione::chiede_uscita() const { return chiede_uscita_ || (fase_ == Fase::replay && replay_ && replay_->chiede_uscita()); }

void ScenaMissione::gioco_chiuso(double attesa_s) {
    if (fase_ == Fase::replay && replay_) {   // il nastro aperto dal debriefing: conta solo se il volo è stato ripreso in mano
        replay_->gioco_chiuso(attesa_s);
        segna_obiettivi(true);   // 1.10.0: il volo del debriefing da cui si era aperto
        return;
    }
    if (fase_ == Fase::debriefing || (fase_ == Fase::quaderno && torna_da_quaderno_ == Fase::debriefing)) segna_obiettivi(true);   // 1.10.0: al tavolo non si torna più
    if (!missione_ || !(fase_ == Fase::volo || (fase_ == Fase::opzioni && torna_da_opzioni_ == Fase::volo))) return;
    fase_ = Fase::volo;
    in_pausa_ = false;
    rientro_al_tavolo_ = false;   // si esce: il tavolo non si apre
    // I comandi fermi e la fine a comando, come il tasto E: va sul nastro, e chi lo rivede finisce allo stesso passo
    ComandiBanco c;
    c.fine_missione = true;
    using Orologio = std::chrono::steady_clock;
    const auto da = Orologio::now();
    do passo(c, 1.0 / 60.0);
    while (fase_ == Fase::volo && std::chrono::duration<double>(Orologio::now() - da).count() < attesa_s);
    if (fase_ == Fase::volo)
        std::fprintf(stderr, "prizrak: il volo non è finito in %.0f s: chiuso senza nastro e senza riga nel libretto\n", attesa_s);
    else
        segna_obiettivi(true);   // 1.10.0
}

}  // namespace prizrak
