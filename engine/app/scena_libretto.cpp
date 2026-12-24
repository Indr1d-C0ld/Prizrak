// Il libretto del pilota nella scena della missione (nodo 117; docs/17_progetto_obiettivi_e_statistiche.md §2): che cosa si raccoglie alla fine del volo, quando si
// scrive la riga, la rettifica del tavolo luminoso, e il volo chiuso con la finestra. ScenaMissione è in scena_missione.hpp.
//
// Si scrive solo con la cartella dei replay, cioè solo nel gioco in finestra: prove, istantanee e nastri rivisti non la impostano (docs/17 §2.4).

#include "scena_missione.hpp"

#include <chrono>
#include <cstdio>
#include <exception>
#include <filesystem>

#include "scena_replay.hpp"

namespace prizrak {

void ScenaMissione::raccogli_libretto(const std::optional<FattiVolo>& fatti) {
    const auto& testa = registro_.testa;
    ContestoSortita c;
    c.versione = PRIZRAK_VERSIONE;
    c.missione = testa.missione;
    c.chiave = chiave_sortita(testa.impronta_finale, registro_.passi(), testa.seme, testa.missione);
    if (missione_->addestramento()) c.genere = missione_->esercizio().libero() ? "libero" : "esercizio";
    else if (testa.missione.rfind("rapida_", 0) == 0) c.genere = "veloce";
    else c.genere = testa.testo_missione.empty() ? "missione" : "editor";
    c.ripreso = ripreso_;
    c.conflitto = conflitto_acceso(), c.qualita = qualita_accesa();
    c.gradino = gradino_del_volo();
    c.visti = visti_del_volo();
    c.fatti = fatti ? &*fatti : nullptr;
    if (volo_->regole().tavolo_108 && materiale_del_volo() && !missione_->addestramento()) c.tavolo = &tavolo_;
    fatti_sortita_ = raccogli_sortita(*missione_, *volo_, conta_, c);
}

// Il libretto si fissa al decollo (e quando si riprende un nastro in mano): cambiarlo dopo vale dal volo dopo
void ScenaMissione::fissa_libretto() { numero_libretto_ = cartella_replay_.empty() ? std::string{} : libretto_in_uso(cartella_libretti(), opzioni_.libretto); }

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

bool ScenaMissione::chiede_uscita() const { return chiede_uscita_ || (fase_ == Fase::replay && replay_ && replay_->chiede_uscita()); }

void ScenaMissione::gioco_chiuso(double attesa_s) {
    if (fase_ == Fase::replay && replay_) {   // il nastro aperto dal debriefing: conta solo se il volo è stato ripreso in mano
        replay_->gioco_chiuso(attesa_s);
        return;
    }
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
}

}  // namespace prizrak
