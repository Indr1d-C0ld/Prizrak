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
    // 0.84.2: il dondolio severo e le luci comode; «tutte le luci» sono i due gruppi che il Prizrak ha, navigazione e formazione (non ha fari
    // d'atterraggio né luci anticollisione), e conta ogni gruppo che si accende o si spegne
    const bool nuovo = regole_.segnali_0842;
    reazione_->segnali_0842(nuovo);
    gesti_.severo(nuovo);
    const Gesto g = gesti_.passo(t, aereo_.rollio(), aereo_.prua(), (luci_nav_ > 0 ? 1u : 0u) | (luci_formazione_ ? 2u : 0u), conf_.carrello_fuori());
    reazione_->gesto(g);
    if (nuovo) {
        // la cabina dice al pilota che cosa il gioco ha riconosciuto: una riga, come ogni altro avviso (nessuna scritta nuova sui pannelli)
        // (0.84.3: sul vetro su due righe corte; il registro tiene la frase intera)
        if (const char* riga = nome_segnale_cabina(g); *riga) annota(riga, righe_segnale_cabina(g));
        if (g == Gesto::luci_regolari) segnale_dato_ = 2;
        if (g == Gesto::luci_irregolari) segnale_dato_ = 3;
        if (regole_.radio_0843) {
            // 0.84.3: MAYDAY si può dire anche da soli, e detto una volta è detto: le frasi dette si possono ridire quando la situazione
            // cambia, cioè quando un intercettore arriva o se ne va
            const bool accanto = reazione_->intercettore_accanto();
            if (!accanto) segnale_dato_ = 0;
            if (accanto != accanto_prima_) radio_dette_ = 0;
            accanto_prima_ = accanto;
        } else if (!reazione_->intercettore_accanto()) segnale_dato_ = 0, radio_dette_ = 0;   // finita l'intercettazione, si ricomincia da capo
        reazione_->radio_soccorso(radio_soccorso_);
        radio_soccorso_ = 0;
        if (g == Gesto::dondolio && !aereo_.a_terra()) serie1_del_prizrak(t);
        serie1_risposte(t);
    }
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
                if (1000 + v.coda == b.id && v.attivo(t_s)) tipo = calendario_->tipi()[static_cast<std::size_t>(v.tipo)].id, marche = mostra(v.nominativo);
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

// --- 0.84.2 (regola segnali_0842) ---

namespace {
// Il caso inverso completo (37 §6, §8 S9), tutte STIMA: dove deve stare il Prizrak perché il suo dondolio sia una serie 1 fatta a quell'aereo
// (davanti, di norma a sinistra, più o meno alla sua quota e sulla sua rotta); quanto ci mette l'altro a reagire; quanto spesso un civile segue
constexpr double S1_AVANTI_MIN_M = 30.0, S1_AVANTI_MAX_M = 700.0, S1_LATO_M = 400.0, S1_QUOTA_M = 200.0, S1_ROTTA_GRADI = 45.0;
constexpr double S1_REAGISCE_S = 5.0, S1_REAGISCE_PIU_S = 10.0, S1_P_CIVILE_SEGUE = 0.7, S1_SEGUE_S = 150.0, S1_ANCORA_S = 60.0;
constexpr double S1_PATTO_TERRA_S = 30.0, S1_PATTO_TERRA_PIU_S = 60.0;
double caso_s1(std::uint64_t seme, std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = (seme * 0x9E3779B97F4A7C15ull) ^ (a * 0xC2B2AE3D27D4EB4Full) ^ (b * 0x165667B19E3779F9ull) ^ 0x0842ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}
}  // namespace

// Il tasto della radio, con l'ascolto di soccorso inserito e un intercettore accanto: la risposta a voce sul canale di soccorso (37 §2.5, §8 S8),
// quella che la situazione chiede: MAYDAY se si è dato «emergenza» con le luci, CAN NOT se si è dato «non posso», WILCO se si sta seguendo chi
// ha fatto la serie 1. Detta due volte, una volta sola. È un'emissione: la sente chiunque ascolti 121,5, e resta registrata. Il caccia della
// NATO la prende come il gesto; quello del Patto non ascolta quella frequenza. Nessun tasto nuovo: è il tasto 5 delle manette, che senza un
// intercettore accanto (o senza una frase da dire) fa quello che faceva. Vero se ha parlato sul canale di soccorso
bool VoloProva::risposta_soccorso(double t_s, double t) {
    // 0.84.3 (regola radio_0843): lo decide la leva SOCCORSO, e nient'altro. Su trasmissione, con la radio accesa, il tasto parla su 121,5
    // sempre, che ci sia o no un intercettore accanto: la frase è quella di prima, e in ogni altro caso MAYDAY, che si può dire da soli.
    // Su ascolto o spenta il tasto parla sul canale scelto, sempre
    const bool leva = regole_.radio_0843;
    if (leva && (radio_leva_soccorso() != 2 || !etere_ || !radio_accesa())) return false;
    if (!leva && (!regole_.segnali_0842 || !segnali_attivi() || !etere_ || !radio_accesa() || !radio_guardia() || !reazione_->intercettore_accanto())) return false;
    const int frase = leva ? frase_soccorso() : segnale_dato_ == 3 ? 3 : segnale_dato_ == 2 ? 2 : reazione_->prizrak_segue(bersaglio()) ? 1 : 0;
    if (frase == 0) return false;
    static constexpr const char* TESTO[4] = {"", "WILCO, WILCO", "CAN NOT, CAN NOT", "MAYDAY, MAYDAY"};
    static constexpr const char* CORTO[4] = {"", "WILCO", "CAN NOT", "MAYDAY"};
    if ((radio_dette_ & (1 << frase)) != 0) {
        annota(std::string("RADIO 121,5: «") + TESTO[frase] + "» GIÀ DETTO", {std::string("121,5: ") + CORTO[frase], "GIÀ DETTO"});
        return true;
    }
    radio_dette_ |= 1 << frase;
    radio_soccorso_ = frase;
    const auto& st = aereo_.stato();
    etere_->parla("SOCCORSO", false, t_s, st.x, st.y, st.z, TESTO[frase], EventoRadio::intercetta);
    annota(std::string("RADIO 121,5: ") + TESTO[frase], {"DETTO SU 121,5:", TESTO[frase]});
    // da soli: nessuno a cui rispondere. Resta una voce su 121,5, e una riga nel verbale
    const bool da_solo = leva && !(segnali_attivi() && reazione_->intercettore_accanto());
    if (da_solo) {
        RigaVerbale r;
        r.t = t, r.nota = true, r.chi = "Prizrak";
        r.gesto = std::string("chiama su 121,5: «") + TESTO[frase] + "», senza un intercettore accanto. La sente chi ascolta quella frequenza";
        verbale_note_.push_back(std::move(r));
    }
    // chi ascolta da terra: le stazioni della frequenza d'emergenza, se il raggio arriva. Una voce registrata è una prova (PROPOSTA DI GIOCO: grado 4,
    // come le luci accese per rispondere)
    const CanaleRadio& guardia = etere_->canali()[static_cast<std::size_t>(etere_->canale_soccorso())];
    bool sentito = false;
    for (const AntennaRadio& a : guardia.antenne) sentito = sentito || EtereRadio::collegamento(terreno_, a.x, a.y, a.z, st.x, st.y, st.z, guardia.khz).stato != Ricezione::Stato::niente;
    if (sentito) prove_.aggiungi(4, ParteProva::nato, t, "radio:soccorso", guardia.stazione + (da_solo ? ": una voce su 121,5, «" : ": una voce su 121,5 che risponde a un'intercettazione, «") + TESTO[frase] + "», registrata");
    return true;
}

// 0.84.3: la frase che il tasto direbbe adesso. La sceglie il gioco: MAYDAY se si è dato «emergenza» con le luci, CAN NOT se si è dato «non
// posso», WILCO se un caccia ha fatto la serie 1 e gli si sta dietro; in ogni altro caso MAYDAY, la frase che si può dire da soli
int VoloProva::frase_soccorso() const {
    if (segnale_dato_ == 3) return 3;
    if (segnale_dato_ == 2) return 2;
    return segnali_attivi() && regole_.segnali_0842 && reazione_->prizrak_segue(bersaglio()) ? 1 : 3;
}

// La cabina dice prima che cosa si dirà: con la leva SOCCORSO su trasmissione, una riga in fondo alla zona degli avvisi dell'HUD. Con la leva
// SILENZIO alzata dice perché il tasto non parlerebbe; a radio spenta niente. Solo lettura: la chiama il disegno
std::string VoloProva::frase_pronta_hud() const {
    if (!regole_.radio_0843 || radio_leva_soccorso() != 2 || !etere_ || !radio_accesa()) return {};
    if (radio_silenzio()) return "121,5: SILENZIO";
    static constexpr const char* CORTO[4] = {"", "WILCO", "CAN NOT", "MAYDAY"};
    const int frase = frase_soccorso();
    return (radio_dette_ & (1 << frase)) != 0 ? std::string("121,5: GIÀ DETTO") : std::string("121,5: ") + CORTO[frase];
}

// Il Prizrak fa lui la serie 1 a un altro aereo: gli si è messo davanti, di norma a sinistra, e ha dondolato le ali (di notte servono le luci
// accese). Chi risponde come (37 §6: «può pretendere solo dentro il proprio spazio aereo»; qui non può pretendere niente, e chi è guardato
// guarda): un civile vede e di norma segue per un po', o chiama sul canale di soccorso; un militare della NATO non segue e riferisce; un aereo
// del Patto chiede a terra. In ogni caso la cosa finisce nei rapporti e fra le prove: è un aereo ignoto che intercetta
void VoloProva::serie1_del_prizrak(double t) {
    if (!calendario_) return;
    const bool buio = notte_ || sole_el_ <= 0.0, luci = luci_nav_ > 0 || luci_formazione_;
    const BersaglioRadar io = bersaglio();
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0, prua_io = std::atan2(io.vx, io.vy);
    const BersaglioRadar* scelto = nullptr;
    double meglio = 1e18, s_avanti = 0.0, s_destra = 0.0, s_su = 0.0;
    for (const BersaglioRadar& b : bersagli_cielo_) {
        if (b.id == 1 || std::hypot(b.vx, b.vy) < 20.0) continue;
        const double pr = std::atan2(b.vx, b.vy), rx = io.x - b.x, ry = io.y - b.y;
        const double avanti = rx * std::sin(pr) + ry * std::cos(pr), destra = rx * std::cos(pr) - ry * std::sin(pr), su = io.z - b.z;
        if (avanti < S1_AVANTI_MIN_M || avanti > S1_AVANTI_MAX_M || std::abs(destra) > S1_LATO_M || std::abs(su) > S1_QUOTA_M) continue;
        if (std::abs(std::remainder(prua_io - pr, 2.0 * std::numbers::pi)) > S1_ROTTA_GRADI * std::numbers::pi / 180.0) continue;
        if (const double d = std::hypot(avanti, destra, su); d < meglio) meglio = d, scelto = &b, s_avanti = avanti, s_destra = destra, s_su = su;
    }
    if (!scelto) return;
    Serie1Data q;
    q.id = scelto->id, q.t = t, q.notte = buio;
    if (scelto->id >= 1000) {
        for (const VoloCalendario& v : calendario_->voli())
            if (1000 + v.coda == scelto->id && v.attivo(t_s)) q.chi = v.nominativo, q.tipo = calendario_->tipi()[static_cast<std::size_t>(v.tipo)].id, q.genere = v.genere == GenereVolo::militare ? (v.patto ? 2 : 1) : 0, q.est = v.patto;
    } else if (const ReazioneAerea::Caccia* c = reazione_->trova(scelto->id)) {
        // chi lo sta intercettando non è qualcuno a cui fare la serie 1: il dondolio lì è la risposta
        if (c->pratica >= 0 && reazione_->per_il_prizrak(c->pratica)) return;
        q.chi = c->nominativo, q.tipo = calendario_->tipi()[static_cast<std::size_t>(c->tipo)].id, q.genere = c->patto ? 2 : 1, q.est = c->patto;
    } else if (std::any_of(intrusi_prova_.begin(), intrusi_prova_.end(), [&](const IntrusoProva& w) { return w.id == scelto->id; })) {
        q.chi = "un aereo militare della NATO", q.genere = 1;
    }
    if (q.chi.empty()) return;   // un missile, una nube di chaff
    // a quello stesso aereo, una volta al minuto al più; e chi ha già risposto non risponde un'altra volta
    for (const Serie1Data& w : serie1_date_)
        if (w.id == q.id && (t - w.t < S1_ANCORA_S || w.esito >= 2)) return;
    // lo vede? lo capisce? La stessa regola degli altri (S4), dal suo posto di pilotaggio
    Sguardo s;
    s.avanti_m = s_avanti, s.destra_m = s_destra, s.su_m = s_su;
    s.notte = buio, s.luci = luci, s.visibilita_m = meteo_ora_.visibilita_m;
    const std::uint64_t seme = difesa_ ? difesa_->seme() : 1986, n = static_cast<std::uint64_t>(serie1_date_.size()) + 1;
    s.caso_visto = caso_s1(seme, static_cast<std::uint64_t>(q.id), n), s.caso_letto = caso_s1(seme, static_cast<std::uint64_t>(q.id) + 500, n);
    const Lettura l = leggi_gesto(s);
    q.esito = !l.visto ? 0 : !l.capito ? 1 : q.genere == 1 ? 4 : q.genere == 2 ? 5 : caso_s1(seme, static_cast<std::uint64_t>(q.id) + 900, n) < S1_P_CIVILE_SEGUE ? 2 : 3;
    // 0.92 (regola qualita_092): la risposta a terra del Patto cade dentro la sua forbice dove dice la qualità del Patto; di linea com'è
    q.t_risposta = t + (q.esito == 5 ? S1_PATTO_TERRA_S + S1_PATTO_TERRA_PIU_S * parte_qualita(true).ritardi.sposta(caso_s1(seme, static_cast<std::uint64_t>(q.id) + 700, n)) : S1_REAGISCE_S + S1_REAGISCE_PIU_S * caso_s1(seme, static_cast<std::uint64_t>(q.id) + 700, n));
    RigaVerbale r;
    r.t = t, r.del_caccia = false, r.chi = mostra(q.chi);   // 0.94: il nome che si mostra; q.chi resta la chiave del calendario
    r.gesto = "fa lui la serie 1 a " + mostra(q.chi) + (q.tipo.empty() || q.tipo == q.chi ? std::string() : " (" + q.tipo + ")") + ": davanti" + (s_destra <= 0.0 ? " a sinistra" : " a destra") + ", dondola le ali" + (buio ? (luci ? ", a luci accese" : ", a luci spente") : "") + ", «seguimi»";
    r.visto = l.visto, r.capito = l.capito, r.perche = l.perche;
    verbale_note_.push_back(std::move(r));
    annota("SEGNALE: «SEGUIMI» (SERIE 1) A " + (q.tipo.empty() ? std::string("UN AEREO MILITARE") : q.tipo), {"SEGNALE: SEGUIMI", "A " + (q.tipo.empty() ? std::string("UN MILITARE") : q.tipo)});
    serie1_date_.push_back(std::move(q));
}

void VoloProva::serie1_risposte(double t) {
    if (!calendario_) return;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    for (Serie1Data& q : serie1_date_) {
        if (q.risposto || t < q.t_risposta) continue;
        q.risposto = true;
        if (q.esito < 2) continue;   // non visto, o non capito: non succede niente, e il verbale dice perché
        const BersaglioRadar io = bersaglio();
        const BersaglioRadar* b = nullptr;
        for (const BersaglioRadar& w : bersagli_cielo_)
            if (w.id == q.id) b = &w;
        if (!b) continue;
        RigaVerbale r;
        r.t = t, r.nota = true, r.chi = mostra(q.chi), r.patto = q.est;
        const std::string visto = q.notte ? "delle luci e una sagoma, di notte" : "un tipo che non conosce, con le stelle rosse";
        const ParteProva parte = q.est ? ParteProva::patto : ParteProva::nato;
        switch (q.esito) {
            case 2: {
                // segue: prende la rotta del Prizrak per un paio di minuti, poi riprende la sua. Lo dice al suo controllo
                const double gradi = std::remainder((std::atan2(io.vx, io.vy) - std::atan2(b->vx, b->vy)) * 180.0 / std::numbers::pi, 360.0);
                if (calendario_->devia(q.chi, t_s, gradi, S1_SEGUE_S)) calendario_toccato_ = true;
                if (etere_) etere_->rapporto(q.chi, t_s, io.x - b->x, io.y - b->y, io.z - b->z, q.notte && luci_nav_ == 0 && !luci_formazione_);
                r.gesto = "ha visto la serie 1 e segue: un civile, di norma, obbedisce a un militare che gli fa «seguimi». Ne prende la rotta per due minuti e mezzo, lo dice al suo controllo, poi riprende la sua. Il Prizrak non può pretendere altro";
                break;
            }
            case 3:
                // non segue, e chiama sulla frequenza d'emergenza: lo sentono tutti
                if (etere_) etere_->parla("SOCCORSO", false, t_s, b->x, b->y, b->z, q.chi + ", INTERCETTATO DA UN AEREO MILITARE NON IDENTIFICATO, NON SEGUO, CHIEDO ISTRUZIONI", EventoRadio::intercetta);
                r.gesto = "ha visto la serie 1 e non segue: chiama sul canale di soccorso, «intercettato da un aereo militare non identificato». Lo sentono tutti quelli che ascoltano 121,5";
                break;
            case 4:
                r.gesto = "ha visto la serie 1 e non segue: un militare della NATO non prende ordini da un aereo ignoto. Riferisce al suo controllo ciò che ha visto: " + visto;
                break;
            default:
                r.gesto = "ha visto la serie 1 e ha chiesto a terra che cosa fare. La terra non sa di nessun intercettore lì: «continui». Non segue, e resta scritto";
                break;
        }
        // PROPOSTA DI GIOCO, sulla scala che c'è: chi è stato intercettato da un aereo ignoto lo racconta, e l'ha visto da vicino. Di giorno un
        // equipaggio descrive tipo e insegne (grado 5, sotto la fotografia); di notte luci e una sagoma (3). Ai nostri resta una riga in un registro (2)
        const int grado = q.genere == 2 ? 2 : q.notte ? 3 : 5;
        prove_.aggiungi(grado, parte, t, std::string(q.est ? "est_" : "") + "segnali:serie1:" + std::to_string(q.id),
                        mostra(q.chi) + ": intercettato da un aereo ignoto che gli ha fatto «seguimi». Ha visto " + visto);
        fatti_cielo_.push_back({FattoCielo::Tipo::incontro, t, mostra(q.chi), "un aereo ignoto gli ha fatto la serie 1, «seguimi»: " + std::string(q.esito == 2 ? "l'ha seguito, e ha fatto rapporto" : q.esito == 3 ? "non l'ha seguito, e ha chiamato su 121,5" : q.esito == 4 ? "non l'ha seguito, e ha riferito" : "ha chiesto a terra, e non l'ha seguito"), q.id});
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
