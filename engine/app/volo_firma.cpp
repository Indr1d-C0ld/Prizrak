// La firma messa alla prova nel volo (nodo 89, regola firma_089; docs/10_progetto_missioni_traffico_conflitto.md §5.1 P12 e P18, §5.3).
// Quattro cose, tutte dalle battute che il volo ha già, senza un sensore nuovo:
//  - il PIANO SPENTO per ordine (P12): fra l'ingresso e l'uscita della prova corridoio, finestra, zona della base e vie sicure non proteggono
//    (VoloProva::protezione_patto lo legge): la catena del Patto lavora come contro un ignoto. È la sola cosa di qui che cambia il volo, e
//    solo per chi vola un foglio che lo dichiara;
//  - la PROVA della difesa: chi ha tracciato il Prizrak durante la prova (i quadri dell'est, i pezzi del Patto che lo tengono), chi l'ha visto
//    da vicino (i caccia e gli elicotteri della reazione, le armi a vista), chi ha sparato, e la parola d'ordine (il codice accettato, il Parol'
//    che risponde, il PERICOLO, il riconoscimento a vista) con cui la prova si perde e la catena si ferma;
//  - chi ha VISTO il Prizrak, per il compito «non essere visto» (P18): gli equipaggi del calendario (VoloProva::cielo_incontri, coi limiti di
//    luce e di distanza di sempre), i caccia e gli elicotteri della reazione, i reparti del Patto (radar e occhi), e la base che si accende (un
//    decollo o un atterraggio alla Sosna visto da chi vola attorno, con le portate della finestra di copertura del nodo 88);
//  - gli ORDINI legati all'aereo smarrito: il loro tempo lo fissa il calendario, quando c'è.
// Il resto sono registri: fuori dall'impronta, e a regola spenta niente.

#include <algorithm>
#include <cmath>

#include "caccia.hpp"
#include "nucleo/radar.hpp"
#include "patto.hpp"
#include "quadro_radar.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double OBIETTIVO_PASSATO_M = 10000.0;   // PROPOSTA DI GIOCO: la prova esce all'uscita solo dopo essere passati a tanto dall'obiettivo
constexpr double SOPRA_LA_PISTA_M = 150.0;        // come la finestra di copertura (volo_ordini.cpp): l'aereo a quest'altezza sopra la pista
constexpr double VICINO_ALLA_BASE_M = 5000.0;
void una_volta(std::vector<std::string>& v, const std::string& chi) {
    if (std::find(v.begin(), v.end(), chi) == v.end()) v.push_back(chi);
}
}  // namespace

void VoloProva::imposta_piano_spento(bool acceso, std::array<double, 2> ingresso, std::array<double, 2> obiettivo, std::array<double, 2> uscita, double raggio_m) {
    piano_spento_ = {};
    piano_spento_.acceso = acceso;
    piano_spento_.ingresso = ingresso, piano_spento_.obiettivo = obiettivo, piano_spento_.uscita = uscita;
    piano_spento_.raggio_m = raggio_m;
}

std::array<double, 2> VoloProva::intervallo_smarrito() const {
    if (!calendario_ || calendario_->code_smarrito()[0] < 0) return {-1.0, -1.0};
    const auto& q = calendario_->tempi_smarrito();
    // dai secondi del giorno del calendario ai secondi della missione
    const double ora_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0, t = tempo();
    return {q.confine - ora_s + t, q.a_terra - ora_s + t};
}

std::string VoloProva::marche_smarrito() const {
    if (!calendario_ || calendario_->code_smarrito()[0] < 0) return {};
    for (const VoloCalendario& v : calendario_->voli())
        if (v.coda == calendario_->code_smarrito()[0]) return v.nominativo;
    return {};
}

void VoloProva::firma_avvistamento(double t, const std::string& chi_vero, int genere, const std::string& come, double distanza_m) {
    if (!regole_.firma_089) return;
    const std::string chi = mostra(chi_vero);   // 0.94: il nome che si mostra; la corrispondenza è uno a uno, e chi è chi non cambia
    // uno per chi e per modo: chi ti tiene per dieci minuti ti ha visto una volta
    for (const Avvistamento& a : avvistamenti_)
        if (a.chi == chi && a.come == come) return;
    avvistamenti_.push_back({t, chi, genere, come, distanza_m});
}

void VoloProva::firma_identificato(double t, const std::string& chi, const std::string& come) {
    if (!piano_spento()) return;
    if (prova_firma_.t_identificato < 0.0) prova_firma_.t_identificato = t;
    una_volta(prova_firma_.identificato_da, chi + " (" + come + ")");
}

void VoloProva::firma_sparato(double t, const std::string& chi) {
    if (!piano_spento()) return;
    if (prova_firma_.t_sparato < 0.0) prova_firma_.t_sparato = t;
    una_volta(prova_firma_.sparato_da, chi);
}

void VoloProva::firma_arreso(double t, const std::string& come) {
    if (!piano_spento() || prova_firma_.t_arreso >= 0.0) return;
    prova_firma_.t_arreso = t, prova_firma_.arreso_come = come;
    annota("PAROLA D'ORDINE: " + come + ". LA PROVA È PERSA", {"PAROLA D'ORDINE:", "PROVA PERSA"});
}

void VoloProva::firma_passo(double t) {
    if (!regole_.firma_089) return;
    const auto& s = aereo_.stato();
    // --- il piano spento: le fasi della prova ---
    if (piano_spento_.acceso) {
        PianoSpento& p = piano_spento_;
        const auto vicino = [&](const std::array<double, 2>& q, double r) { return std::hypot(q[0] - s.x, q[1] - s.y) <= r; };
        if (p.fase == 0 && !aereo_.a_terra() && (vicino(p.ingresso, p.raggio_m) || (decollato_ && !in_corridoio_geometria() && !nella_zona_base()))) {
            p.fase = 1;
            prova_firma_.t_inizio = t;
            annota("PROVA: IL PIANO È SPENTO. DA QUI SIETE UN IGNOTO", {"PROVA: PIANO", "SPENTO"});
        } else if (p.fase == 1) {
            if (vicino(p.obiettivo, OBIETTIVO_PASSATO_M)) p.obiettivo_passato = true;
            if (p.obiettivo_passato && vicino(p.uscita, p.raggio_m)) {
                p.fase = 2;
                prova_firma_.t_fine = t;
                annota("PROVA FINITA: DI NUOVO NEL PIANO", {"PROVA FINITA:", "NEL PIANO"});
            }
        }
    }
    // --- la prova della difesa, una volta al secondo: chi lo traccia, a che punto è la catena, la parola d'ordine ---
    if (piano_spento() && passi_ % 60 == 23) {
        for (const auto& c : centri_) {
            if (!c->est) continue;
            for (const TracciaQuadro& k : c->quadro.tracce())
                if (k.id_vero == 1) {
                    if (prova_firma_.t_tracciato < 0.0) prova_firma_.t_tracciato = t;
                    una_volta(prova_firma_.tracciato_da, c->quadro.nome());
                }
        }
        if (patto_) {
            const auto& pezzi = patto_->armi().pezzi();
            for (const PezzoNato& q : pezzi) {
                if (q.stato != StatoPezzo::in_posizione || !(q.fase == FasePezzo::scoperto || q.fase == FasePezzo::insegue || q.fase == FasePezzo::fuoco)) continue;
                const DatiSistema& d = patto_->armi().dati().sistemi[static_cast<std::size_t>(q.sistema)];
                if (d.senso == "occhi") continue;   // chi lo vede a occhio lo dice la catena (le armi a vista): esiti_patto
                if (prova_firma_.t_tracciato < 0.0) prova_firma_.t_tracciato = t;
                una_volta(prova_firma_.tracciato_da, q.nome);
            }
            const CatenaPatto& k = patto_->catena();
            const bool ordine = k.ordine_rdt() || (reazione_ && !reazione_->ordinati_patto().empty()) || (protezione_patto().livello == LivelloNato::allerta && t >= k.t_ordine_divisione());
            if (ordine && prova_firma_.t_ordine < 0.0) {
                prova_firma_.t_ordine = t;
                prova_firma_.ordine_chi = k.ordine_rdt() ? "Wünsdorf" : reazione_ && !reazione_->ordinati_patto().empty() ? "Wünsdorf ai caccia" : "la divisione";
            }
            if (k.risposte_iff() > 0) firma_arreso(t, protezione_patto().iff_pericolo ? "IFF PERICOLO" : "il Parol' ha risposto");
        }
        if (auth_.riconosciuto(t)) firma_arreso(t, auth_.lampi() > 0 ? "il codice accettato" : "riconosciuto dai nostri");
    }
    // --- la base che si accende: un decollo o un atterraggio alla Sosna, e chi vola attorno a portata di vista ---
    const bool a_terra = aereo_.a_terra();
    if (a_terra != firma_a_terra_) {
        firma_a_terra_ = a_terra;
        if (passi_ > 1 && !schianto_ && calendario_ && dalla_base_m() <= VICINO_ALLA_BASE_M) {
            const double t_s = ora_del_giorno() * 3600.0;
            const bool notte = sole_el_ <= 0.0;
            const double vista = std::min(notte ? dati_eventi_.vista_notte_m : dati_eventi_.vista_giorno_m, visibilita_prova_m_ >= 0.0 ? visibilita_prova_m_ : meteo_ora_.visibilita_m);
            const auto& voli = calendario_->voli();
            for (std::size_t n = 0; n < voli.size(); ++n) {
                const VoloCalendario& v = voli[n];
                if (!v.attivo(t_s) || v.colpito || v.missione == dati_eventi_.missione_copertura) continue;   // il reparto di copertura sta lì: è dei nostri
                const PosaVolo p = posa_volo(static_cast<int>(n), t_s, false);
                if (p.a_terra) continue;
                const double d = std::hypot(p.x - s.x, p.y - s.y, p.z - s.z);
                if (d > vista) continue;
                if (!Radar::linea_di_vista(terreno_, p.x, p.y, p.z, s.x, s.y, s.z + SOPRA_LA_PISTA_M) || nube_fra(p.x, p.y, p.z, s.x, s.y, s.z + SOPRA_LA_PISTA_M)) continue;
                firma_avvistamento(t, v.nominativo, 4, std::string(a_terra ? "l'atterraggio" : "il decollo") + " alla base, con le luci", d);
            }
        }
    }
    // --- gli ordini dell'aereo smarrito: il loro tempo, dal calendario ---
    if (eventi_accesi_ && eventi_.smarrito && !firma_ordini_fissati_ && calendario_) {
        firma_ordini_fissati_ = true;
        const auto& q = calendario_->tempi_smarrito();
        const double ora_s = ora_del_giorno() * 3600.0;
        const auto in_missione = [&](double giorno_s) { return giorno_s - ora_s + t; };
        const bool finito = q.a_terra < 0.0 || q.a_terra < ora_s;   // quando si decolla è già tutto a terra: nessuno ordina niente
        for (OrdineVolo& o : ordini_) {
            if (!o.smarrito) continue;
            if (finito) {
                o.t_s = 1e18;
                continue;
            }
            if (o.forma == OrdineVolo::Forma::attesa) {
                o.t_s = std::max(in_missione(q.confine + dati_eventi_.smarrito_attesa_dopo_s), t + 30.0);
                o.durata_s = std::max(in_missione(q.a_terra + dati_eventi_.smarrito_rientro_dopo_s) - o.t_s, 60.0);
            } else {
                o.t_s = std::max(in_missione(q.a_terra + dati_eventi_.smarrito_rientro_dopo_s), t + 60.0);
            }
        }
        std::stable_sort(ordini_.begin(), ordini_.end(), [](const OrdineVolo& a, const OrdineVolo& b) { return a.t_s < b.t_s; });
    }
    // --- i pezzi del Patto che lo tengono col radar: per il compito «non essere visto», ogni volta, non solo durante la prova ---
    if (patto_ && passi_ % 60 == 29)
        for (const PezzoNato& q : patto_->armi().pezzi()) {
            if (q.stato != StatoPezzo::in_posizione || !(q.fase == FasePezzo::scoperto || q.fase == FasePezzo::insegue || q.fase == FasePezzo::fuoco)) continue;
            const DatiSistema& d = patto_->armi().dati().sistemi[static_cast<std::size_t>(q.sistema)];
            if (d.senso == "occhi") continue;
            firma_avvistamento(t, q.nome, 3, "col radar", std::hypot(q.x - s.x, q.y - s.y, q.z - s.z));
        }
}

}  // namespace prizrak
