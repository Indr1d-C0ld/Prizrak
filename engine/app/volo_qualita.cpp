// La qualità dell'avversario nel volo (nodo 92, regola qualita_092; docs/10_progetto_missioni_traffico_conflitto.md §3.7). Vedi app/qualita.hpp.
// Il volo tiene i due livelli (NATO e Patto) e li dà a chi ha forbici da spostare, appena nasce e ogni volta che cambiano:
//  - NATO: lo schema e la reazione dei pezzi (ArmiNato), l'ordine di decollo dei caccia d'allarme, il confronto col piano del centro militare e
//    dei centri dell'ovest, l'attenzione e la chiamata dei controllori civili dell'ovest, la chiamata del militare su 121,5;
//  - Patto: la catena e la reazione dei pezzi (DifesaPatto, anche quella contro gli aerei NATO), l'ordine di decollo, il permesso, gli avvisi e
//    la decisione a terra dei caccia, i centri e i controllori dell'est, la risposta a terra quando il Prizrak fa la serie 1 a un caccia del Patto.
// Dalla 0.99 (regola forbici_099; dossier 38 §1 punto 2) il Patto ha anche tre valori con un punto per livello: la soglia del fuoco a vista dei
// pezzi (le due catene), il risponditore guasto delle ondate (qui, rientro_fuori_corridoio_098), la cadenza della guida da terra (i caccia).
// A regola spenta tutti di linea: ForbiceQualita restituisce la posizione estratta così com'è, e il volo è quello di prima bit per bit.

#include <filesystem>

#include "caccia.hpp"
#include "nato.hpp"
#include "patto.hpp"
#include "volo_prova.hpp"

namespace prizrak {

const DatiQualita& VoloProva::dati_qualita() const {
    if (!dati_qualita_) dati_qualita_ = std::make_unique<DatiQualita>(DatiQualita::carica(dati_ + "/scenari/qualita.toml"));
    return *dati_qualita_;
}

QualitaParte VoloProva::parte_qualita(bool patto) const {
    // di linea non serve il file: tutta la forbice, sempre
    const Qualita q = patto ? qualita_patto_ : qualita_nato_;
    if (!regole_.qualita_092 || q == Qualita::di_linea) return QualitaParte{};
    QualitaParte r = dati_qualita().parte(q);
    // 0.99 (regola forbici_099; dossier 38): le tre forbici con fonte sono del Patto (il fuoco a vista, il risponditore delle ondate, la guida da
    // terra). Per la NATO, e a regola spenta, i valori di oggi
    if (!patto || !regole_.forbici_099) {
        const QualitaParte oggi;
        r.fuoco_vista = oggi.fuoco_vista, r.p_risponditore = oggi.p_risponditore, r.gci_s = oggi.gci_s;
    }
    return r;
}

void VoloProva::qualita(Qualita nato, Qualita patto) {
    qualita_nato_ = nato, qualita_patto_ = patto;
    applica_qualita();
}

void VoloProva::applica_qualita() {
    const QualitaParte n = parte_qualita(false), p = parte_qualita(true);
    if (nato_) nato_->qualita(n);
    if (patto_) patto_->qualita(p);
    if (patto_nato_) patto_nato_->qualita(p);
    if (reazione_) reazione_->qualita(n.ritardi, p.ritardi), reazione_->gci_patto(p.gci_s);
    risponditore_q_ = p.p_risponditore;   // 0.99: il risponditore guasto delle ondate del Patto (< 0: quello di avversario_098.toml)
    for (auto& c : centri_) {
        c->quadro.qualita(c->est ? p.ritardi : n.ritardi);
        c->controllore.qualita(c->est ? p : n);
    }
}

}  // namespace prizrak
