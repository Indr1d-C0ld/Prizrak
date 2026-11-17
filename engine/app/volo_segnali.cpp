// I segnali d'intercettazione nel volo (correzione 0.84.1, regola segnali_0841; dossier 37; app/segnali.*, app/caccia_segnali.cpp). VoloProva
// riconosce i gesti del pilota dai comandi che ci sono già (rollio, luci, carrello: nessun tasto nuovo), li passa a chi lo sta guardando, dice
// ai caccia se è fermo a terra e se la terra del Patto, cercando, troverebbe chi sa della sortita. Poi il caso inverso (S9): che cosa il pilota
// del Prizrak riesce a identificare a vista d'un altro aereo, secondo la luce e la distanza; il passaggio sulla pista di casa dondolando le
// ali, senza radio (S11, PROPOSTA DI GIOCO su una fonte debole); il verbale per il debriefing (S10). Con la regola spenta niente di qui gira.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "caccia.hpp"
#include "patto.hpp"
#include "segnali.hpp"
#include "testo.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
// S9, tutte STIMA sui casi del dossier 37 §6: di giorno un aereo si vede da lontano, il tipo si legge sotto i 500 m (di notte sotto i 300, e
// solo se ha le luci), le marche sotto i 100 m e solo di giorno
constexpr double VEDE_GIORNO_M = 5000.0, VEDE_NOTTE_M = 8000.0, TIPO_GIORNO_M = 500.0, TIPO_NOTTE_M = 300.0, MARCHE_M = 100.0;
// S11, STIMA: quanto vicino alla pista di casa e quanto basso deve passare perché la torre lo veda dondolare
constexpr double TORRE_M = 2500.0, TORRE_QUOTA_M = 700.0;
}  // namespace

bool VoloProva::segnali_attivi() const { return regole_.segnali_0841 && patto_ != nullptr && reazione_ != nullptr; }

void VoloProva::segnali_passo(double t) {
    if (!reazione_) return;
    reazione_->segnali_0841(regole_.segnali_0841 && patto_ != nullptr);
    if (!segnali_attivi()) return;
    if (!piste_date_) {
        // le piste militari del teatro, dove sono davvero e come sono orientate: un intercettore ci porta l'intercettato. Non la Sosna (non è su
        // nessuna carta) e non gli aeroporti civili
        piste_date_ = true;
        std::vector<Campo> piste;
        for (const Luogo& l : luoghi_->tutti())
            if (l.pista_m > 0.0 && (l.fazione == "patto" || l.fazione == "nato") && l.nome.find("Sosna") == std::string::npos) piste.push_back({l.nome, l.x, l.y, suolo_ruote(l.x, l.y), l.pista_prua, l.fazione == "patto", true});
        reazione_->piste_vere(piste);
    }
    const bool luci = luci_nav_ > 0 || luci_formazione_, buio = notte_ || sole_el_ <= 0.0;
    const Gesto g = gesti_.passo(t, aereo_.rollio(), luci, conf_.carrello_fuori());
    reazione_->gesto(g);
    if (passi_ % 60 == 23 || !terra_sa_fatto_) {
        // la terra trova chi sa della sortita se si è dentro la sua finestra oraria, senza un'esercitazione che distrae e senza la crisi
        const Protezione pr = protezione_patto();
        terra_sa_ = pr.finestra && !pr.esercitazione && pr.livello == LivelloNato::pace && stato_.tensione < 2.0;
        terra_sa_fatto_ = true;
        // gli aerei militari della NATO in cielo: per i caccia del Patto, oltre il confine, sono intrusi (D61)
        std::vector<int> nato;
        if (calendario_) {
            const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
            for (const auto& c : reazione_->caccia())
                if (!c->patto && c->fase != ReazioneAerea::Fase::in_attesa) nato.push_back(c->id);
            for (const VoloCalendario& v : calendario_->voli())
                if (v.genere == GenereVolo::militare && !v.patto && v.attivo(t_s)) nato.push_back(1000 + v.coda);
            for (const IntrusoProva& q : intrusi_prova_) nato.push_back(q.id);
        }
        reazione_->militari_nato(std::move(nato));
        osserva_passo(t);
    }
    reazione_->intercettato(fermo() != Fermo::no, terra_sa_);
    // S11 (PROPOSTA DI GIOCO: la fonte è un estratto di forum, 37 §5): il passaggio sulla pista di casa dondolando le ali, di notte con le luci,
    // vuol dire «ho la radio in avaria». La torre risponde accendendo le luci di pista
    if (g == Gesto::dondolio && !torre_vista_ && !aereo_.a_terra() && (!buio || luci)) {
        const auto& s = aereo_.stato();
        for (const PistaGuida& p : piste_guida())
            if (p.nostra && std::hypot(p.x - s.x, p.y - s.y) < TORRE_M && s.z - p.z < TORRE_QUOTA_M) {
                torre_vista_ = true;
                annota("TORRE " + p.nome + ": VISTO IL PASSAGGIO E IL DONDOLIO. LUCI DI PISTA ACCESE: ATTERRI");
                RigaVerbale r;
                r.t = t, r.patto = true, r.nota = true, r.chi = "Prizrak";
                r.gesto = "passa sulla pista di casa dondolando le ali" + std::string(buio ? ", con le luci accese" : "") + ": «radio in avaria». La torre l'ha visto e accende le luci di pista";
                verbale_note_.push_back(std::move(r));
            }
    }
}

// S9, il caso inverso: il Prizrak va a vedere un altro aereo. Che cosa riesce a identificare dipende dalla luce, dalla distanza e da dove sta
// l'altro rispetto alla cabina. Non può pretendere niente: guarda, e quel che vede finisce nel rapporto. Una volta al secondo
void VoloProva::osserva_passo(double t) {
    if (!calendario_ || aereo_.a_terra()) return;
    const bool buio = notte_ || sole_el_ <= 0.0;
    const BersaglioRadar io = bersaglio();
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    for (const BersaglioRadar& b : bersagli_cielo_) {
        if (b.id == 1) continue;
        const double rx = b.x - io.x, ry = b.y - io.y, rz = b.z - io.z, d = std::sqrt(rx * rx + ry * ry + rz * rz);
        if (d > std::min(buio ? VEDE_NOTTE_M : VEDE_GIORNO_M, meteo_ora_.visibilita_m)) continue;
        std::string tipo, marche;
        bool sue_luci = true;   // di notte, in pace, chi vola ha le luci accese
        if (b.id >= 1000) {
            for (const VoloCalendario& v : calendario_->voli())
                if (1000 + v.coda == b.id && v.attivo(t_s)) tipo = calendario_->tipi()[static_cast<std::size_t>(v.tipo)].id, marche = v.nominativo;
        } else if (const ReazioneAerea::Caccia* c = reazione_ ? reazione_->trova(b.id) : nullptr) {
            // chi lo sta intercettando è già nel verbale, passo per passo: qui si conta chi è lui ad andare a vedere
            if (c->pratica >= 0 && reazione_->per_il_prizrak(c->pratica)) continue;
            tipo = calendario_->tipi()[static_cast<std::size_t>(c->tipo)].id, marche = "il numero sulla deriva";
            sue_luci = c->luci || c->faro;
        } else if (std::any_of(intrusi_prova_.begin(), intrusi_prova_.end(), [&b](const IntrusoProva& q) { return q.id == b.id; })) {
            tipo = "aereo militare della NATO", marche = "numero di coda";
        }
        if (tipo.empty()) continue;   // un missile, una nube di chaff
        // solo la geometria della cabina: l'altro portato a 100 m nella stessa direzione
        Sguardo s;
        s.avanti_m = (rx * io.avanti[0] + ry * io.avanti[1] + rz * io.avanti[2]) / std::max(d, 1.0) * 100.0;
        s.destra_m = (rx * io.destra[0] + ry * io.destra[1] + rz * io.destra[2]) / std::max(d, 1.0) * 100.0;
        s.su_m = -(rx * io.giu[0] + ry * io.giu[1] + rz * io.giu[2]) / std::max(d, 1.0) * 100.0;
        s.notte = buio, s.luci = sue_luci, s.dalla_cabina = true;
        if (!leggi_gesto(s).visto) continue;
        const int livello = !buio && d < MARCHE_M ? 3 : d < (buio ? TIPO_NOTTE_M : TIPO_GIORNO_M) ? 2 : 1;
        auto q = std::find_if(osservati_.begin(), osservati_.end(), [&b](const Osservato& o) { return o.id == b.id; });
        if (q == osservati_.end()) osservati_.push_back({b.id, 0, t, d, {}}), q = osservati_.end() - 1;
        if (livello <= q->livello) continue;
        q->livello = livello, q->t = t, q->distanza_m = d;
        q->che_cosa = livello == 3 ? tipo + ", marche lette: " + marche : livello == 2 ? tipo : buio ? "luci e una sagoma" : "un aereo, tipo non riconosciuto";
        if (livello < 2) continue;   // la sagoma lontana non fa notizia: resta nel conto
        annota(livello == 3 ? "A VISTA: " + tipo + " " + marche + ", MARCHE LETTE A " + numero(d, 0) + " M" : "A VISTA: UN " + tipo + " A " + numero(d, 0) + " M" + (buio ? ", DI NOTTE SOLO IL TIPO" : ""));
        RigaVerbale r;
        r.t = t, r.nota = true, r.chi = "Prizrak";
        r.gesto = "identifica a vista " + q->che_cosa + " a " + numero(d, 0) + " m" + (buio ? ", di notte" : "") + (livello == 2 && !buio ? ": per le marche bisogna scendere sotto i 100 m" : "") +
                  ". Va nel rapporto; non gli può chiedere niente";
        verbale_note_.push_back(std::move(r));
    }
}

std::vector<RigaVerbale> VoloProva::verbale_segnali() const {
    std::vector<RigaVerbale> r = verbale_note_;
    if (reazione_) r.insert(r.end(), reazione_->verbale().begin(), reazione_->verbale().end());
    std::stable_sort(r.begin(), r.end(), [](const RigaVerbale& a, const RigaVerbale& b) { return a.t < b.t; });
    return r;
}

// Per il sommario del debriefing: quanti passi a verbale, quanti segnali non visti o non capiti, e il perché del primo
std::string VoloProva::riga_segnali() const {
    if (!reazione_ || reazione_->verbale().empty()) return {};
    int gesti = 0, persi = 0;
    const RigaVerbale* primo = nullptr;
    for (const RigaVerbale& r : reazione_->verbale()) {
        if (r.nota) continue;
        ++gesti;
        if (r.visto && r.capito) continue;
        ++persi;
        if (!primo) primo = &r;
    }
    std::string s = "Intercettazione: " + std::to_string(gesti) + (gesti == 1 ? " segnale" : " segnali") + " a verbale (pagina VERBALE). ";
    if (persi == 0) return s + "Tutti visti e capiti.";
    s += std::to_string(persi) + (persi == 1 ? " non visto o non capito" : " non visti o non capiti") + ". Il primo: " + (primo->del_caccia ? primo->chi : std::string("il tuo")) + ", " + primo->gesto + ": " + primo->perche + ".";
    return s;
}

}  // namespace prizrak
