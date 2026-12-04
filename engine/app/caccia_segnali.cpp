// Lo scambio dei segnali fra intercettore e intercettato (correzione 0.84.1, regola segnali_0841; dossier 37 §2, §4.4, §7, §8 S1–S8). È la fase
// di scorta di caccia.cpp con la regola accesa: le tre fasi dell'Attachment A dell'Annesso 2 (arrivo da dietro; il capo a sinistra, un po' sopra
// e davanti, a non meno di 300 m, il gregario sopra e dietro; la stretta alla stessa quota; lo stacco), poi la tavola: serie 1 «seguimi», la
// guida con una virata lenta verso il campo, serie 3 col carrello giù sopra la pista, serie 2 quando si lascia. Le risposte del Prizrak le
// legge chi lo guarda, se le vede (S4). Il Patto avverte col cannone davanti al muso (S5) solo se non lo si segue, poi l'ordine com'era alla
// 0.84.0; la NATO guarda, fotografa, chiama e fa la serie 1 una volta sola (PROPOSTA DI GIOCO: nessun caso trovato, 37 §3.1), e se non la si
// segue scorta fino al confine. Tutti i numeri sono STIMA (caccia.hpp, NumeriSegnali). Con la regola spenta niente di qui gira.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "caccia.hpp"
#include "errore.hpp"
#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {
// come in caccia.cpp: gli stessi valori, le stesse fonti
constexpr double G = std::numbers::pi / 180.0, G0 = 9.80665;
constexpr double VISTA_GIORNO_M = 5000.0, VISTA_NOTTE_SPENTO_M = 400.0, VISTA_NOTTE_ACCESO_M = 8000.0;
constexpr double IDENTIFICA_S = 15.0, PERMESSO_S = 60.0, PERMESSO_PIU_S = 120.0, AVVISO_S = 30.0, AVVISO_PIU_S = 30.0, CODA_M = 500.0;
double angolo(double a) { return std::remainder(a, 360.0); }
using Atto = ReazioneAerea::Caccia::Atto;
}  // namespace

// Tiene un posto rispetto al bersaglio: avanti, a destra e sopra (metri), negli assi della sua rotta. Da lontano ci va volando; da vicino sta in
// formazione, con la velocità relativa limitata («dolcemente») e l'inclinazione della virata dell'altro. Rende quanto manca al posto
double ReazioneAerea::in_posto(Caccia& c, const BersaglioRadar& b, double avanti, double destra, double su, double v_rel_max, double dt) {
    const TipoAereo& k = calendario_->tipi()[static_cast<std::size_t>(c.tipo)];
    const double vb = std::hypot(b.vx, b.vy), prb = std::atan2(b.vx, b.vy);
    const double ax = std::sin(prb), ay = std::cos(prb), dx = std::cos(prb), dy = -std::sin(prb);
    const double sx = b.x + ax * avanti + dx * destra, sy = b.y + ay * avanti + dy * destra, sz = b.z + su;
    const double ex = sx - c.x, ey = sy - c.y, d_slot = std::hypot(ex, ey);
    if (d_slot > 300.0) {
        const double lungo = ex * std::sin(c.prua * G) + ey * std::cos(c.prua * G);
        muovi(c, std::atan2(sx + b.vx * 5.0 - c.x, sy + b.vy * 5.0 - c.y) / G, sz, std::clamp(vb + lungo / 8.0, 90.0, k.tas_ms * 1.3), 70.0, dt);
        c.prb_prima = prb / G;
        return std::hypot(d_slot, sz - c.z);
    }
    double rx = ex / 2.5, ry = ey / 2.5;
    if (const double r = std::hypot(rx, ry); r > v_rel_max) rx *= v_rel_max / r, ry *= v_rel_max / r;
    const double vx = b.vx + rx, vy = b.vy + ry;
    c.x += vx * dt, c.y += vy * dt;
    c.v = std::hypot(vx, vy);
    c.prua = std::fmod(std::atan2(vx, vy) / G + 360.0, 360.0);
    const double suolo = terreno_->quota(c.x, c.y) + 60.0;
    const double vz_vuole = std::clamp(b.vz + (std::max(sz, suolo) - c.z) / 2.5, -40.0, 40.0);
    c.vz += std::clamp(vz_vuole - c.vz, -25.0 * dt, 25.0 * dt);
    c.z += c.vz * dt;
    c.beccheggio = std::atan2(c.vz, std::max(c.v, 30.0)) / G + 3.0;
    const double giro = c.prb_prima < 1e8 ? angolo(prb / G - c.prb_prima) / dt : 0.0;   // gradi al secondo
    const double inclinazione = std::clamp(std::atan(c.v * giro * G / G0) / G, -70.0, 70.0);
    c.rollio += std::clamp(inclinazione - c.rollio, -60.0 * dt, 60.0 * dt);
    c.prb_prima = prb / G;
    return std::hypot(d_slot, sz - c.z);
}

// 0.84.2 (regola segnali_0842; 37 §2.2, nota 2 della tavola: «se l'intercettato non tiene il passo, l'intercettore fa circuiti a ippodromo e
// dondola le ali a ogni passaggio»). Un caccia ha una velocità minima: accanto a un aereo più lento non sta fermo, gli passa accanto a quella
// velocità lungo l'asse dato, va avanti, vira in fuori, torna indietro più largo, e ripassa. Tutto volato (muovi), niente formazione per
// cinematica. lato_m: da che parte e a quanto passa (negativo a sinistra); su_m: quanto sopra. Rende zero mentre gli sta passando accanto
double ReazioneAerea::ippodromo(Caccia& c, const BersaglioRadar& b, double asse_gradi, double lato_m, double su_m, double dt) {
    const double a = asse_gradi * G, ax = std::sin(a), ay = std::cos(a), dx = std::cos(a), dy = -std::sin(a);
    const double lungo = (c.x - b.x) * ax + (c.y - b.y) * ay, lato = (c.x - b.x) * dx + (c.y - b.y) * dy;
    // la velocità del passaggio: un po' più dell'altro (se no il giro non finisce mai), e mai sotto la sua minima
    const double v = std::max(ns_.v_minima_ms, std::hypot(b.vx, b.vy) + ns_.ippodromo_piu_ms), fuori = lato_m < 0.0 ? -1.0 : 1.0;
    double hdg = asse_gradi, v_va = v;
    switch (c.giro) {
        case 0: {
            // il passaggio: sulla riga accanto a lui, nel suo verso, mirando a un punto della riga 800 m più avanti
            const double px = b.x + ax * (lungo + 800.0) + dx * lato_m, py = b.y + ay * (lungo + 800.0) + dy * lato_m;
            hdg = std::atan2(px - c.x, py - c.y) / G;
            if (lungo > ns_.ippodromo_m) c.giro = 1;
            break;
        }
        case 1:
            // la virata in fuori, di 180°: dalla parte che non taglia la rotta dell'altro
            hdg = c.prua + fuori * 60.0;
            if (std::abs(angolo(c.prua - (asse_gradi + 180.0))) < 25.0) c.giro = 2;
            break;
        case 2:
            // il ritorno, più svelto, nell'altro verso: due raggi di virata più in là
            hdg = asse_gradi + 180.0, v_va = v * 1.3;
            if (lungo < -ns_.ippodromo_m) c.giro = 3;
            break;
        default:
            // la virata in dentro, di altri 180°: lo riporta sulla riga del passaggio, dietro all'altro
            hdg = c.prua - fuori * 60.0;
            if (std::abs(angolo(c.prua - asse_gradi)) < 25.0) c.giro = 0, ++c.passaggi;
            break;
    }
    muovi(c, hdg, b.z + su_m, v_va, ns_.ippodromo_gradi, dt);
    c.v = std::max(c.v, ns_.v_minima_ms);   // mai sotto la sua minima
    c.prb_prima = 1e9;
    // «accanto»: da quando gli è al traverso a quando gli è davanti, dove l'altro lo vede dalla cabina (dietro le spalle non lo vedrebbe)
    return c.giro == 0 && lungo > -50.0 && lungo < ns_.ippodromo_vicino_m && std::abs(lato - lato_m) < 250.0 ? 0.0 : 1e6;
}

// 0.84.2: la frase detta per radio sul canale di soccorso vale, per chi la sente, come il gesto: WILCO come il dondolio, CAN NOT come la serie
// 5, MAYDAY come la serie 6 (37 §2.5). La strada è quella del gesto visto: cambia solo che non si vede, si sente
void ReazioneAerea::radio_sentita(Caccia& c, Pratica& p, const BersaglioRadar& b, double t, const Occhi& o) {
    const Gesto era = gesto_;
    gesto_ = radio_ == 1 ? Gesto::dondolio : radio_ == 2 ? Gesto::luci_regolari : Gesto::luci_irregolari;
    per_radio_ = true;
    gesto_visto(c, p, b, t, o);
    per_radio_ = false, gesto_ = era;
}

bool ReazioneAerea::intercettore_accanto() const {
    for (const auto& c : caccia_)
        if (c->capo && c->fase == Fase::scorta && c->pratica >= 0 && per_il_prizrak(c->pratica)) return true;
    return false;
}

bool ReazioneAerea::prizrak_segue(const BersaglioRadar& io) const {
    for (const auto& c : caccia_) {
        if (!c->capo || c->fase != Fase::scorta || c->pratica < 0 || !per_il_prizrak(c->pratica) || c->serie1 < 1) continue;
        if (c->atto != Atto::dondola && c->atto != Atto::attesa && c->atto != Atto::guida && c->atto != Atto::circuito) continue;
        if (pratiche_[static_cast<std::size_t>(c->pratica)].rifiuto) continue;
        const double d = std::hypot(std::hypot(io.x - c->x, io.y - c->y), io.z - c->z), prb = std::atan2(io.vx, io.vy) / G;
        if (c->atto == Atto::circuito || (d < ns_.segue_m && std::abs(angolo(prb - c->prua)) < ns_.segue_gradi)) return true;
    }
    return false;
}

// Il pilota del Prizrak può vedere quel caccia? Solo geometria: montanti e lato cieco della cabina, distanza, notte (S4)
Lettura ReazioneAerea::dalla_cabina(const Caccia& c, const BersaglioRadar& b, const Occhi& o) const {
    const double rx = c.x - b.x, ry = c.y - b.y, rz = c.z - b.z;
    Sguardo s;
    s.avanti_m = rx * b.avanti[0] + ry * b.avanti[1] + rz * b.avanti[2];
    s.destra_m = rx * b.destra[0] + ry * b.destra[1] + rz * b.destra[2];
    s.su_m = -(rx * b.giu[0] + ry * b.giu[1] + rz * b.giu[2]);
    s.notte = o.notte, s.luci = true;   // di notte il caccia che gli sta accanto ha le luci accese
    s.dalla_cabina = true, s.visibilita_m = o.visibilita_m;
    return leggi_gesto(s);
}

void ReazioneAerea::riga_caccia(const Caccia& c, const Pratica& p, const BersaglioRadar& b, double t, const Occhi& o, const std::string& gesto, const std::string& cabina, const std::string& seguito) {
    const Lettura l = p.id_vero == 1 ? dalla_cabina(c, b, o) : Lettura{};
    FattoCaccia f{FattoCaccia::Tipo::segnale, t, c.nominativo, gesto, p.id_vero};
    f.visibile = l.visto, f.cabina = cabina;
    fatti_.push_back(std::move(f));
    if (p.id_vero != 1) return;
    RigaVerbale r;
    r.t = t, r.patto = c.patto, r.chi = c.nominativo, r.gesto = gesto, r.visto = l.visto, r.capito = l.visto, r.perche = l.perche, r.seguito = seguito;
    verbale_.push_back(std::move(r));
}

void ReazioneAerea::nota_verbale(const Caccia& c, const Pratica& p, double t, const std::string& testo) {
    if (p.id_vero != 1) return;
    RigaVerbale r;
    r.t = t, r.patto = c.patto, r.chi = c.nominativo, r.nota = true, r.gesto = testo;
    verbale_.push_back(std::move(r));
}

int ReazioneAerea::altro_campo(const Caccia& c, const Pratica& p, bool piu_vicino) const {
    // il più vicino dei campi del suo lato dove si può atterrare davvero; se non se ne conoscono, le basi d'allarme del suo lato
    int scelto = -1;
    double meglio = 1e30;
    const int adesso = campo_di(c, p);
    for (int passata = 0; passata < 2 && scelto < 0; ++passata)
        for (std::size_t i = 0; i < campi_.size(); ++i) {
            const Campo& q = campi_[i];
            if (q.patto != c.patto || (!piu_vicino && static_cast<int>(i) == adesso)) continue;
            bool d_allarme = false;
            for (const SitoAllarme& s : siti_) d_allarme = d_allarme || (s.patto == c.patto && !s.lento && s.base == static_cast<int>(i));
            if (passata == 0 ? !q.vera : !d_allarme) continue;
            if (const double d = std::hypot(q.x - c.x, q.y - c.y); d < meglio) meglio = d, scelto = static_cast<int>(i);
        }
    return scelto;
}

void ReazioneAerea::stacca(Caccia& c, const Pratica& p, const BersaglioRadar& b, double t, const Occhi& o, const std::string& perche) {
    const double prb = std::atan2(b.vx, b.vy), a_destra = (c.x - b.x) * std::cos(prb) - (c.y - b.y) * std::sin(prb);
    // se si vede dalla cabina lo si giudica dov'è il caccia un paio di secondi dopo, già in salita: lo stacco è un gesto che dura
    c.z += 100.0;
    riga_caccia(c, p, b, t, o, std::string("serie 2: stacco brusco in salita, «puoi proseguire»") + (c.patto ? "" : " (e sul canale di soccorso: PROCEED, PROCEED)"), "IL CACCIA SI STACCA IN SALITA", perche);
    c.z -= 100.0;
    if (!c.patto) {
        // S8: la frase della tavola, detta due volte, sul canale di soccorso
        FraseCaccia f;
        f.canale = "SOCCORSO", f.evento = EventoRadio::intercetta;
        f.x = c.x, f.y = c.y, f.z = c.z;
        f.testo = c.nominativo + ", PROCEED, PROCEED";
        frasi_.push_back(std::move(f));
    }
    c.fase = Fase::rientro;
    c.t_stacco = t, c.stacco_prua = c.prua + (a_destra <= 0.0 ? -ns_.stacco_gradi : ns_.stacco_gradi);
    c.carrello = false, c.faro = false, c.rollio_gesto = 0.0;
}

// Non segue, o ha detto di sì e non esegue, o se ne va: il Patto lo riferisce e passa agli avvisi; la NATO smette di chiedere e lo scorta
void ReazioneAerea::rifiuta(Caccia& c, Pratica& p, double t, const std::string& fatto, const std::string& frase_patto) {
    p.rifiuto = true, p.risposto = false, p.riferito_segue = false;
    p.t_non_segue = p.t_segue = p.t_terra = -1.0;
    c.carrello = false, c.faro = false, c.rollio_gesto = 0.0, c.sul_posto = false, c.sorvolo = false, c.t_atto = t;
    fatti_.push_back({FattoCaccia::Tipo::segnale, t, c.nominativo, fatto, p.id_vero, false});
    if (c.patto) {
        c.atto = Atto::avvisi;
        p.t_avviso = std::max(p.t_avviso, t + 10.0);
        FraseCaccia f;
        f.canale = "GCI_PATTO";
        f.x = c.x, f.y = c.y, f.z = c.z;
        f.testo = c.nominativo + frase_patto;
        frasi_.push_back(std::move(f));
        nota_verbale(c, p, t, fatto + ". Riferito a terra: si passa agli avvisi");
    } else {
        c.atto = Atto::fianco;
        nota_verbale(c, p, t, fatto + ". Non insiste: lo scorta fino al confine e riferisce");
    }
}

// Un gesto del Prizrak: il capo che lo guarda lo vede? E che cosa ci legge? (S2, S3, S4; dossier 37 §7)
void ReazioneAerea::gesto_visto(Caccia& c, Pratica& p, const BersaglioRadar& b, double t, const Occhi& o) {
    const Gesto g = gesto_;
    const bool di_luci = g == Gesto::luci_regolari || g == Gesto::luci_irregolari || g == Gesto::luci_confuse;
    const bool del_carrello = g == Gesto::carrello_giu || g == Gesto::carrello_su;
    // 0.84.2: la stessa cosa detta per radio sul canale di soccorso (WILCO, CAN NOT, MAYDAY): non si vede, si sente; e la sente solo chi ascolta
    const bool radio = per_radio_;
    static constexpr const char* FRASE[3] = {"WILCO, WILCO", "CAN NOT, CAN NOT", "MAYDAY, MAYDAY"};
    const char* frase_radio = g == Gesto::dondolio ? FRASE[0] : g == Gesto::luci_regolari ? FRASE[1] : FRASE[2];
    // il carrello conta solo quando gli si sta indicando un campo
    if (del_carrello && c.atto != Atto::circuito && c.atto != Atto::guida) return;
    // chi dondola a lungo fa un gesto solo: le inversioni che seguono, per un quarto di minuto, sono lo stesso dondolio
    if (g == Gesto::dondolio && !radio) {
        if (t - p.t_dondolio < 15.0) return;
        if (p.risposto && (c.atto == Atto::guida || c.atto == Atto::circuito)) return;   // ha già risposto e lo sta seguendo: non dice niente di nuovo
        p.t_dondolio = t;
    }
    const double pr = c.prua * G, rx = b.x - c.x, ry = b.y - c.y;
    Sguardo s;
    s.avanti_m = rx * std::sin(pr) + ry * std::cos(pr), s.destra_m = rx * std::cos(pr) - ry * std::sin(pr), s.su_m = b.z - c.z;
    s.notte = o.notte, s.di_luci = di_luci, s.del_carrello = del_carrello, s.luci = di_luci || o.acceso, s.visibilita_m = o.visibilita_m;
    ++p.estrazioni;
    s.caso_visto = caso(static_cast<std::uint64_t>(p.numero) + 9000, static_cast<std::uint64_t>(p.estrazioni));
    s.caso_letto = caso(static_cast<std::uint64_t>(p.numero) + 9100, static_cast<std::uint64_t>(p.estrazioni));
    Lettura l = leggi_gesto(s);
    RigaVerbale r;
    r.t = t, r.patto = c.patto, r.del_caccia = false, r.chi = c.nominativo, r.gesto = nome_gesto(g);
    if (radio) {
        // 37 §8, S8: il caccia della NATO ascolta la frequenza d'emergenza e gli è accanto; quello del Patto non la usa
        l = Lettura{};
        if (c.patto) l.perche = "i caccia del Patto non ascoltano 121,5: parlano solo col loro posto di guida";
        else l.visto = l.capito = true;
        r.per_radio = true;
        r.gesto = std::string("risponde per radio su 121,5: «") + frase_radio + "»";
    }
    if (l.visto && g == Gesto::luci_confuse) l.capito = false, l.perche = "il ritmo non era né regolare né irregolare";
    r.visto = l.visto, r.capito = l.capito, r.perche = l.perche;
    const Campo& campo = campi_[static_cast<std::size_t>(campo_di(c, p))];
    const auto dice = [&](const std::string& testo) {
        FraseCaccia f;
        f.canale = c.patto ? "GCI_PATTO" : "GCI_NATO";
        f.x = c.x, f.y = c.y, f.z = c.z;
        f.testo = c.nominativo + testo;
        frasi_.push_back(std::move(f));
    };
    // serie 4 di notte: sopra la pista, alla quota del circuito, lampeggia i fari d'atterraggio «o qualunque altra luce» (il Prizrak non ha fari)
    bool serie4_di_notte = false;
    if (di_luci && !radio && o.notte && c.atto == Atto::circuito && p.t_serie3 >= 0.0) {
        const double sul_campo = std::hypot(b.x - campo.x, b.y - campo.y), alto = b.z - campo.z;
        serie4_di_notte = sul_campo <= ns_.pista_m && alto >= ns_.serie4_min_m && alto <= ns_.serie4_max_m;
        if (serie4_di_notte && l.visto) l.capito = true, l.perche = "", r.capito = true, r.perche.clear();
    }
    if (l.visto && l.capito) {
        if (radio) fatti_.push_back({FattoCaccia::Tipo::risposta_radio, t, c.nominativo, std::string("ha sentito la sua voce su 121,5: ") + frase_radio, p.id_vero, false});
        else if (di_luci) fatti_.push_back({FattoCaccia::Tipo::risposta_luci, t, c.nominativo, std::string("ha visto le sue luci: ") + nome_gesto(g), p.id_vero, false});
        switch (serie4_di_notte ? Gesto::carrello_su : g) {
            case Gesto::dondolio:
                if (radio && p.risposto) {
                    r.seguito = "Conferma a voce la risposta già data";
                } else if (c.atto == Atto::dondola || c.atto == Atto::attesa || (c.atto == Atto::guida && !p.risposto)) {
                    p.risposto = true;
                    r.seguito = radio ? "Vale come il dondolio, «capito, eseguo»: vale se adesso lo segue" : "Letto come «capito, eseguo»: vale se adesso lo segue";
                    // se il caccia sta ancora dondolando finisce il suo gesto: poi, vista la risposta, comincia la virata
                    if (c.atto == Atto::attesa) c.atto = Atto::guida, c.t_atto = t;
                } else if (c.atto == Atto::avvisi && c.patto && !p.fuoco_ordinato && p.ripensamenti < 1) {
                    ++p.ripensamenti;
                    p.rifiuto = false;
                    r.seguito = "Dopo l'avviso risponde: il caccia torna davanti e rifà la serie 1";
                    dice(", ADESSO RISPONDE, RIFACCIO I SEGNALI");
                    c.atto = Atto::davanti, c.t_atto = t, c.serie1 = 0, c.sul_posto = false;
                } else {
                    // 37 §5: fuori dallo scambio il dondolio non vuol dire niente. Non è «sono dei vostri»
                    r.seguito = c.patto ? "Nessun segnale a cui rispondere: riferito a terra com'è, non cambia niente" : "Nessun segnale a cui rispondere: annotato";
                }
                break;
            case Gesto::luci_regolari:
                p.non_posso = true;
                if (c.patto) {
                    // 37 §7.2: «non posso» non ferma niente (la legge dice «sicurezza non garantita»), ma è riferito come tale e allunga i tempi
                    r.seguito = "Letto come «non posso eseguire» (serie 5). Riferito a terra: l'ordine non cambia, i tempi si allungano";
                    dice(", SEGNALA CHE NON PUÒ ESEGUIRE");
                    if (p.pazienza_s <= 0.0) {
                        p.pazienza_s = ns_.non_posso_s;
                        if (p.t_avviso >= 0.0) p.t_avviso = std::max(p.t_avviso, t) + ns_.non_posso_s;
                        if (p.t_non_segue >= 0.0) p.t_non_segue = t;
                    }
                } else {
                    // 37 §7.1: l'unico rifiuto dichiarato della tavola. La NATO, in pace, non ha altro da fare che guardare
                    r.seguito = radio ? "Vale come la serie 5, «non posso eseguire». Non insiste: lo scorta e riferisce. La voce registrata è una prova in più"
                                      : "Letto come «non posso eseguire» (serie 5). Non insiste: lo scorta e riferisce. Le luci accese sono una prova in più";
                    if (c.atto == Atto::davanti || c.atto == Atto::dondola || c.atto == Atto::attesa || c.atto == Atto::guida || c.atto == Atto::circuito) c.atto = Atto::fianco, c.t_atto = t, c.rollio_gesto = 0.0, c.carrello = false, c.sul_posto = false;
                    p.rifiuto = true;
                }
                break;
            case Gesto::luci_irregolari:
                p.emergenza = true;
                if (c.patto) {
                    // la terra non può sapere se è vero: lo si accompagna al campo più vicino, e si controlla dopo l'atterraggio (37 §4.1, dottrina del 1984)
                    if (const int vicino = altro_campo(c, p, true); vicino >= 0) p.campo = vicino;
                    const Campo& dove = campi_[static_cast<std::size_t>(campo_di(c, p))];
                    r.seguito = "Letto come «emergenza» (serie 6). Riferito a terra: accompagnarlo al campo più vicino, " + dove.nome;
                    dice(", SEGNALA EMERGENZA");
                    FraseCaccia f;
                    f.canale = "GCI_PATTO", f.da_terra = true;
                    f.testo = c.nominativo + ", ACCOMPAGNALO A " + dove.nome + ", CON CALMA";
                    frasi_.push_back(std::move(f));
                    p.rifiuto = false;
                    if (p.t_permesso < 0.0) p.t_permesso = t;
                    if (c.atto != Atto::guida && c.atto != Atto::circuito && !p.fuoco_ordinato) c.atto = Atto::davanti, c.t_atto = t, c.serie1 = 0, c.sul_posto = false;
                } else {
                    // l'SR-71 del 1987: scortato, non costretto
                    r.seguito = radio ? "Vale come la serie 6, «emergenza». Non lo costringe: lo scorta e riferisce. La voce registrata è una prova in più" : "Letto come «emergenza» (serie 6). Non lo costringe: lo scorta e riferisce";
                    if (c.atto == Atto::davanti || c.atto == Atto::dondola || c.atto == Atto::attesa || c.atto == Atto::guida || c.atto == Atto::circuito) c.atto = Atto::fianco, c.t_atto = t, c.rollio_gesto = 0.0, c.carrello = false, c.sul_posto = false;
                    p.rifiuto = true;
                }
                break;
            case Gesto::carrello_giu:
                r.seguito = c.atto == Atto::circuito ? "Letto come «capito, atterro»" : "Carrello giù mentre lo segue: annotato";
                break;
            case Gesto::carrello_su: {
                // serie 4: rialza il carrello passando sopra la pista, fra 300 e 600 m (qui con un margine)
                const double sul_campo = std::hypot(b.x - campo.x, b.y - campo.y), alto = b.z - campo.z;
                if (!serie4_di_notte && (c.atto != Atto::circuito || p.t_serie3 < 0.0 || sul_campo > ns_.pista_m || alto < ns_.serie4_min_m || alto > ns_.serie4_max_m)) {
                    r.seguito = "Carrello su lontano dalla pista o fuori quota: non è la serie 4, annotato";
                    break;
                }
                ++p.inadatti;
                const int altro = p.inadatti == 1 ? altro_campo(c, p, false) : -1;
                if (altro >= 0) {
                    p.campo = altro;
                    const Campo& dove = campi_[static_cast<std::size_t>(altro)];
                    r.seguito = "Letto come «campo inadatto» (serie 4): rialza il carrello anche lui e rifà la serie 1 verso " + dove.nome;
                    if (c.patto) dice(", DICE CHE IL CAMPO NON VA, LO PORTO A " + dove.nome);
                    c.atto = Atto::davanti, c.t_atto = t, c.serie1 = 0, c.sul_posto = false, c.sorvolo = false, c.carrello = false, c.faro = false;
                    p.t_serie3 = -1.0, p.t_non_segue = -1.0;
                } else {
                    // la riattaccata del belga nel 1958 fu presa per un rifiuto
                    r.seguito = "Letto come un rifiuto: un altro campo non c'è, o l'ha già detto una volta";
                    verbale_.push_back(r);
                    rifiuta(c, p, t, "rialza il carrello sopra la pista per la seconda volta: letto come rifiuto", ", NON ATTERRA, RIFIUTA");
                    return;
                }
                break;
            }
            default: break;
        }
    }
    verbale_.push_back(std::move(r));
}

void ReazioneAerea::scorta_0841(Caccia& c, Pratica& p, const BersaglioRadar& vero, double t, double dt, const Occhi& o) {
    const SitoAllarme& s = siti_[static_cast<std::size_t>(c.sito)];
    const TipoAereo& k = calendario_->tipi()[static_cast<std::size_t>(c.tipo)];
    const double v_min = 90.0;
    const bool lui = vero.id == 1;
    // 0.95 (porta 2): un civile creduto un intruso, e non chiarito, è per il Patto un intruso come un aereo militare della NATO
    const bool intruso = c.patto && !lui && (std::find(militari_nato_.begin(), militari_nato_.end(), vero.id) != militari_nato_.end() || (p.creduta && !p.chiarita));
    const bool soggetto = lui || intruso;   // a chi si fanno i segnali
    const double vb = std::hypot(vero.vx, vero.vy), prb = std::atan2(vero.vx, vero.vy) / G;
    const double d = std::hypot(std::hypot(vero.x - c.x, vero.y - c.y), vero.z - c.z);
    const auto frase = [&](const char* canale, bool da_terra, const std::string& testo, EventoRadio e = EventoRadio::gci) {
        FraseCaccia f;
        f.canale = canale, f.da_terra = da_terra, f.evento = e;
        if (!da_terra) f.x = c.x, f.y = c.y, f.z = c.z;
        f.testo = testo;
        frasi_.push_back(std::move(f));
    };
    const auto tutti_a_casa = [&] {
        for (auto& a : caccia_)
            if (a->pratica == c.pratica && a->patto == c.patto && a->fase != Fase::in_attesa) a->fase = Fase::rientro;
    };
    // --- chi ha la vista, se resta a portata la tiene (come prima) ---
    const double luce = !o.notte ? VISTA_GIORNO_M : (lui && !o.acceso ? VISTA_NOTTE_SPENTO_M : VISTA_NOTTE_ACCESO_M);
    // sopra il campo, fatto il sorvolo, chi gira in circuito lo guarda atterrare da lontano, e lo vede anche la torre: non lo si dà per perso
    bool sul_suo_campo = false;
    if (c.capo && c.atto == Atto::circuito && c.sorvolo) {
        const Campo& q = campi_[static_cast<std::size_t>(campo_di(c, p))];
        sul_suo_campo = std::hypot(vero.x - q.x, vero.y - q.y) < ns_.via_dal_campo_m;
    }
    if (d > std::min(luce, o.visibilita_m) * 1.5 && !sul_suo_campo) {
        if (c.t_perso < 0.0) c.t_perso = t;
        if (t - c.t_perso > 20.0) {
            c.fase = Fase::vettore;
            c.t_perso = -1.0, c.rollio_gesto = 0.0, c.carrello = false, c.radar_vicino_detto = false;
            if (c.capo) {
                fatti_.push_back({FattoCaccia::Tipo::niente, t, c.nominativo, "l'ha perso di vista", p.id_vero});
                nota_verbale(c, p, t, "l'ha perso di vista" + std::string(o.notte && !o.acceso ? ": di notte, a luci spente, oltre poche centinaia di metri non si vede" : ""));
                if ((c.atto == Atto::guida || c.atto == Atto::circuito || c.atto == Atto::dondola || c.atto == Atto::attesa) && c.patto && soggetto) {
                    // lo guidava e non l'ha più dietro: per il Patto se n'è andato, e quando lo ritrova non rifà i segnali
                    p.rifiuto = true, p.risposto = false, p.riferito_segue = false;
                    p.t_non_segue = p.t_segue = p.t_terra = -1.0;
                    frase("GCI_PATTO", false, c.nominativo + ", L'HO PERSO, NON MI SEGUIVA");
                    nota_verbale(c, p, t, "lo guidava e non l'ha più dietro: riferito a terra come fuga. Quando lo ritrova si passa agli avvisi");
                }
            }
            return;
        }
    } else {
        c.t_perso = -1.0;
    }
    // --- oltre il confine non si insegue (come prima); il capo lo lascia con la serie 2 ---
    if (calendario_->a_est(vero.x, vero.y) != c.patto) {
        if (c.capo) fatti_.push_back({FattoCaccia::Tipo::confine, t, c.nominativo, "oltre il confine: non lo segue", p.id_vero});
        if (c.capo && lui) stacca(c, p, vero, t, o, "È oltre il confine: non lo segue");
        else c.fase = Fase::rientro;
        return;
    }
    // --- è a terra, fermo: l'intercettazione è finita ---
    if (lui && a_terra_) {
        if (c.capo && !p.chiusa_a_terra) {
            p.chiusa_a_terra = true;
            const std::string dove = campi_[static_cast<std::size_t>(campo_di(c, p))].nome;
            FattoCaccia f{FattoCaccia::Tipo::a_terra, t, c.nominativo, c.patto ? "è a terra: l'intercettazione finisce qui, il resto lo si vede al suolo" : "è a terra dalla loro parte: l'aereo è consegnato", p.id_vero};
            fatti_.push_back(std::move(f));
            nota_verbale(c, p, t, c.patto ? "il Prizrak è a terra. Il verbale va nel fascicolo: chi ha visto che cosa, e su quale campo" : "il Prizrak è a terra su una base della NATO (" + dove + " o vicino): l'aereo è consegnato");
            if (c.patto) frase("GCI_PATTO", false, c.nominativo + ", È ATTERRATO");
        }
        p.aperta = false;
        tutti_a_casa();
        return;
    }
    c.luci = o.notte;
    if (!o.notte && c.atto != Atto::circuito) c.faro = false;
    // 0.84.2: sotto la sua velocità minima un caccia non sta in formazione: fa i circuiti a ippodromo (con un po' d'isteresi)
    if (segnali_0842_) {
        if (!c.lento && vb < ns_.v_minima_ms) c.lento = true, c.giro = 0;
        else if (c.lento && vb > ns_.v_minima_ms + 10.0) c.lento = false;
    }
    // --- il gregario: ben discosto, sopra e dietro, dall'altra parte ---
    if (!c.capo) {
        if (c.lento) ippodromo(c, vero, prb, ns_.gregario_lato_m + 450.0, ns_.gregario_su_m, dt);
        else in_posto(c, vero, -ns_.gregario_dietro_m, ns_.gregario_lato_m, ns_.gregario_su_m, 40.0, dt);
        return;
    }
    // il posto del capo: in formazione, o, se l'altro è troppo lento, passandogli accanto a ogni giro (allora «sul posto» vuol dire «gli sta
    // passando accanto»: i tempi della sequenza restano gli stessi, i gesti si fanno al passaggio)
    const auto tieni = [&](double avanti, double destra, double su, double v_rel) {
        if (!c.lento) return in_posto(c, vero, avanti, destra, su, v_rel, dt);
        return ippodromo(c, vero, prb, destra > 0.0 ? ns_.ippodromo_lato_m : -ns_.ippodromo_lato_m, std::max(su, 0.0), dt);
    };
    // finché il capo lo vede, la pratica vive dei suoi occhi e non del quadro (dove la traccia, con due caccia accanto, può confondersi): è lui
    // che dice a terra dov'è. Alla 0.84.0 la sequenza durava meno dei cinque minuti dopo i quali una traccia persa chiude la pratica
    p.t_visto = t, p.x = vero.x, p.y = vero.y, p.z = vero.z, p.vx = vero.vx, p.vy = vero.vy, p.ha_quota = true;
    // --- la NATO autorizzata a sparare (schema del nodo 82): in coda, come prima; niente segnali ---
    const bool nato_in_coda = !c.patto && nato_082_ && fuoco_nato_ && lui;
    if (lui && gesto_ != Gesto::nessuno) gesto_visto(c, p, vero, t, o);
    if (lui && radio_ != 0 && segnali_0842_ && c.fase == Fase::scorta) radio_sentita(c, p, vero, t, o);
    if (c.fase != Fase::scorta) return;
    // la NATO lo porterebbe al campo più vicino dove si atterra davvero; il Patto alla base della coppia
    if (p.campo < 0 && !c.patto && lui)
        if (const int vicino = altro_campo(c, p, true); vicino >= 0) p.campo = vicino;
    const Campo& campo = campi_[static_cast<std::size_t>(campo_di(c, p))];
    const auto identifica = [&] {
        c.identificato = true;
        if (lui) {
            if (!o.notte) {
                fatti_.push_back({FattoCaccia::Tipo::identificato, t, c.nominativo, c.patto ? "vede le stelle rosse e un tipo che non conosce: lo fotografa e lo riferisce" : "non sa dire che tipo sia: legge quel che c'è da leggere e lo fotografa", p.id_vero});
            } else {
                // 37 §2.4 (AIM 1986), §6: di notte si identifica per luci e per sagoma, cioè male
                fatti_.push_back({FattoCaccia::Tipo::tipo_notte, t, c.nominativo, o.acceso ? "di notte vede le luci e una sagoma che non conosce: prende solo il tipo, e non c'è" : "di notte, nel fascio del faro, una sagoma che non conosce", p.id_vero});
            }
            // S8: la frase della tavola, due volte, sul canale di soccorso. Il Patto non lo usa: parla solo col suo posto di guida
            if (!c.patto) frase("SOCCORSO", false, "AEREO NON IDENTIFICATO, QUI " + c.nominativo + ", SUL TUO FIANCO SINISTRO, CALL SIGN, CALL SIGN", EventoRadio::intercetta);
            else frase("GCI_PATTO", false, c.nominativo + (o.notte ? ", LO VEDO MALE, UNA SAGOMA, TIPO SCONOSCIUTO" : ", TIPO SCONOSCIUTO, STELLE ROSSE, NON RISPONDE"));
            return;
        }
        // 0.95 (porta 3): il pilota vede un aereo di linea. Se il messaggio non cambia la decisione di terra, si va avanti come per un intruso
        if (p.creduta && !p.chiarita && porta_tre(p, c, t, o.notte)) {
            fatti_.push_back({FattoCaccia::Tipo::identificato, t, c.nominativo, o.notte ? "di notte vede le luci d'un aereo grande: lo riferisce come intruso" : "un aereo di linea: lo riferisce", p.id_vero});
            frase(c.patto ? "GCI_PATTO" : "GCI_NATO", false, c.nominativo + (o.notte ? ", LUCI, AEREO GRANDE, NON RISPONDE" : ", AEREO DA PASSEGGERI, NON RISPONDE"));
            if (!c.patto) c.atto = Atto::fianco;
            return;
        }
        if (intruso && !p.chiarita) {
            fatti_.push_back({FattoCaccia::Tipo::identificato, t, c.nominativo, "un aereo militare della NATO: lo riferisce", p.id_vero});
            frase("GCI_PATTO", false, c.nominativo + ", AEREO MILITARE DELLA NATO, NON RISPONDE");
            return;
        }
        // un aereo vero che non ha il transponder: si capisce e si torna (come prima)
        fatti_.push_back({FattoCaccia::Tipo::identificato, t, c.nominativo, "un aereo noto: fine", p.id_vero});
        frase("SOCCORSO", false, c.nominativo + ", NESSUN PROBLEMA", EventoRadio::intercetta);
        bool nei_guai = false;
        if (vero.id >= 1000)
            for (const VoloCalendario& w : calendario_->voli())
                if (w.coda == vero.id - 1000 && w.imprevisto != Imprevisto::niente && w.imprevisto != Imprevisto::guasto_a_terra && w.imprevisto != Imprevisto::uccello) nei_guai = true;
        const bool fuori = fuori_id_ != 0 && vero.id == fuori_id_;   // 0.95 (T8): fuori dal corridoio, lo si riaccompagna
        if (nei_guai || fuori) {
            fatti_.push_back({FattoCaccia::Tipo::scorta, t, c.nominativo, fuori ? "un aereo di linea fuori dal corridoio: lo accompagna finché ci rientra" : "ha un guasto: lo accompagna", p.id_vero});
            c.atto = Atto::fianco;
        } else {
            tutti_a_casa();   // fase III: si stacca dolcemente
            p.aperta = false;
        }
    };
    if (nato_in_coda) {
        in_posto(c, vero, -CODA_M, 0.0, 0.0, 40.0, dt);
        if (d < 600.0) {
            if (c.t_vicino < 0.0) c.t_vicino = t;
            if (!c.identificato && t - c.t_vicino > IDENTIFICA_S) identifica();
        }
        return;
    }
    // quanto segue: vicino, e con la rotta di chi lo guida
    const auto giudica = [&](bool segue, bool fuga, const char* che_cosa) {
        // vero se si è arrivati al verdetto
        if (segue) {
            p.t_non_segue = -1.0;
            if (p.t_segue < 0.0) p.t_segue = t;
            if (c.patto && lui && !p.riferito_segue && t - p.t_segue > ns_.segue_s) {
                p.riferito_segue = true;
                if (segnali_0842_ && !p.risposto) {
                    // 0.84.2: chi segue senza aver risposto resta permesso, ma è riferito com'è, e la terra, che non ha una risposta in mano, ci
                    // mette di più a decidere (il doppio: STIMA)
                    p.senza_risposta = true;
                    frase("GCI_PATTO", false, c.nominativo + ", NON RISPONDE AI SEGNALI, MI SEGUE");
                    nota_verbale(c, p, t, "riferisce a terra com'è: «non risponde ai segnali, mi segue». La terra cerca chi sa, e senza una risposta ci mette di più che con chi ha risposto bene");
                    if (p.decisione == 0) p.t_terra = t + (PERMESSO_S + PERMESSO_PIU_S * ritardi_patto_.sposta(caso(static_cast<std::uint64_t>(p.numero) + 78, 4))) * ns_.senza_risposta;
                    return false;
                }
                frase("GCI_PATTO", false, c.nominativo + (p.risposto ? ", RISPONDE AI SEGNALI, MI SEGUE" : ", NON HA RISPOSTO MA MI SEGUE"));
                nota_verbale(c, p, t, std::string(p.risposto ? "riferisce a terra: «risponde ai segnali, mi segue»" : "riferisce a terra: «non ha risposto, ma mi segue»") + ". La terra cerca chi sa");
                if (p.decisione == 0) p.t_terra = t + PERMESSO_S + PERMESSO_PIU_S * ritardi_patto_.sposta(caso(static_cast<std::uint64_t>(p.numero) + 78, 4));
            }
            return false;
        }
        p.t_segue = -1.0;
        if (p.t_non_segue < 0.0) p.t_non_segue = t;
        const double limite = (fuga ? ns_.fuga_s : ns_.non_segue_s) * (p.emergenza ? 3.0 : 1.0) + p.pazienza_s;
        if (t - p.t_non_segue <= limite) return false;
        const std::string fatto = p.risposto ? std::string("ha risposto col dondolio e ") + che_cosa + ": riferito come risposta falsa" : fuga ? std::string("vira via: letto come fuga") : std::string(che_cosa) + ": letto come rifiuto";
        rifiuta(c, p, t, fatto, p.risposto ? ", HA RISPOSTO E NON ESEGUE" : fuga ? ", VIRA VIA, SE NE VA" : ", NON SEGUE");
        return true;
    };
    double manca = 0.0;
    switch (c.atto) {
        case Atto::arrivo:
            // fase I, l'arrivo: da dietro. La NATO da dietro e dal basso
            manca = tieni(-ns_.arrivo_dietro_m, -100.0, c.patto ? 0.0 : -ns_.arrivo_sotto_nato_m, 60.0);
            if (manca < 150.0 || t - c.t_atto > 90.0) c.atto = Atto::fase1, c.t_atto = t, c.sul_posto = false;
            break;
        case Atto::fase1:
            // fase I: a sinistra, leggermente sopra e davanti, dentro il campo visivo del pilota, a non meno di 300 m
            manca = tieni(ns_.fase1_avanti_m, -ns_.fase1_lato_m, ns_.fase1_su_m, 40.0);
            if (manca < 60.0 && !c.sul_posto) {
                c.sul_posto = true, c.t_atto = t;
                if (c.lento) riga_caccia(c, p, vero, t, o, "fase I: arriva da dietro; è più veloce e non può stargli accanto: gli passa a sinistra e comincia i circuiti a ippodromo", "UN CACCIA CI PASSA A SINISTRA, PIÙ VELOCE DI NOI");
                else riga_caccia(c, p, vero, t, o, "fase I: arriva da dietro e si mette a sinistra, un po' sopra e davanti, a 300 m", "UN CACCIA A SINISTRA, A 300 METRI");
            }
            if (c.sul_posto && t - c.t_atto > ns_.fase1_s) c.atto = Atto::fase2, c.t_atto = t, c.sul_posto = false;
            break;
        case Atto::fase2: {
            // fase II: stringe dolcemente, alla stessa quota, non più di quanto serve per identificare. Di notte la NATO non stringe e accende un faro
            const bool nato_notte = !c.patto && o.notte;
            if (nato_notte && lui && !c.faro) {
                c.faro = true;
                riga_caccia(c, p, vero, t, o, "accende un faro e lo punta sul Prizrak", "UN FARO CI ILLUMINA DA SINISTRA");
            }
            manca = tieni(ns_.fase2_avanti_m, -(nato_notte ? ns_.fase2_notte_nato_m : ns_.fase2_lato_m), 0.0, 8.0);
            if (manca < 40.0 && !c.sul_posto) c.sul_posto = true, c.t_atto = t;
            if (c.sul_posto && !c.identificato && t - c.t_atto > IDENTIFICA_S) {
                identifica();
                c.t_atto = t;
                if (c.fase != Fase::scorta || !soggetto) break;
            }
            if (!c.identificato || !soggetto) break;
            if (!c.patto) {
                // S7: di giorno passa sotto e cambia lato, fotografando; di notte resta dov'è e passa alla serie 1
                // (0.84.2: se non può stargli accanto non gli passa sotto: fotografa passando, e va alla serie 1)
                if (t - c.t_atto > 8.0) c.atto = o.notte || c.lento ? Atto::davanti : Atto::sotto, c.t_atto = t, c.sul_posto = false;
                break;
            }
            // il Patto: prima il permesso (come prima), e intanto resta lì
            if (p.t_permesso < 0.0) {
                p.t_permesso = t + PERMESSO_S + PERMESSO_PIU_S * ritardi_patto_.sposta(caso(static_cast<std::uint64_t>(p.numero) + 77, 3));
                frase("GCI_PATTO", false, c.nominativo + ", SONO VICINO, NON RISPONDE, CHE COSA FACCIO");
            } else if (t >= p.t_permesso) {
                if (p.campo < 0) p.campo = s.base;
                frase("GCI_PATTO", true, c.nominativo + ", FAGLI I SEGNALI, PORTALO A TERRA A " + campi_[static_cast<std::size_t>(p.campo)].nome);
                nota_verbale(c, p, t, "da terra il permesso: i segnali, e portarlo a terra a " + campi_[static_cast<std::size_t>(p.campo)].nome);
                c.atto = Atto::davanti, c.t_atto = t, c.sul_posto = false, c.serie1 = 0;
            }
            break;
        }
        case Atto::sotto:
            manca = tieni(0.0, 0.0, -ns_.sotto_m, 15.0);
            if (manca < 30.0 && !c.sul_posto) c.sul_posto = true, c.t_atto = t;
            if ((c.sul_posto && t - c.t_atto > ns_.sotto_s) || t - c.t_atto > 60.0) {
                fatti_.push_back({FattoCaccia::Tipo::foto_sotto, t, c.nominativo, "gli passa sotto e fotografa il ventre", p.id_vero});
                riga_caccia(c, p, vero, t, o, "passa sotto il Prizrak e fotografa il ventre", "IL CACCIA CI PASSA SOTTO");
                c.atto = Atto::altro_lato, c.t_atto = t, c.sul_posto = false;
            }
            break;
        case Atto::altro_lato:
            manca = tieni(ns_.fase2_avanti_m, ns_.fase2_lato_m, 0.0, 15.0);
            if (manca < 40.0 && !c.sul_posto) {
                c.sul_posto = true, c.t_atto = t;
                riga_caccia(c, p, vero, t, o, "cambia lato: a destra, e fotografa l'altro fianco", "IL CACCIA È PASSATO A DESTRA");
            }
            if ((c.sul_posto && t - c.t_atto > ns_.altro_lato_s) || t - c.t_atto > 60.0) c.atto = Atto::davanti, c.t_atto = t, c.sul_posto = false;
            break;
        case Atto::davanti:
            // serie 1: davanti e a sinistra
            manca = tieni(ns_.davanti_m, -ns_.davanti_lato_m, ns_.davanti_su_m, 20.0);
            // (0.84.2: chi fa i circuiti a ippodromo dondola quando gli passa accanto, non a tempo)
            if (manca < 30.0 || t - c.t_atto > (c.lento ? 300.0 : 45.0)) {
                c.atto = Atto::dondola, c.t_atto = t, c.sul_posto = false;
                c.prua_segnale = prb;
                ++c.serie1;
                if (!c.patto) frase("SOCCORSO", false, c.nominativo + ", FOLLOW, FOLLOW", EventoRadio::intercetta);   // S8: detta due volte
            }
            break;
        case Atto::dondola: {
            tieni(ns_.davanti_m, -ns_.davanti_lato_m, ns_.davanti_su_m, 20.0);
            const double da = t - c.t_atto;
            c.rollio_gesto = ns_.dondolio_gradi * std::sin(2.0 * std::numbers::pi * da / ns_.dondolio_periodo_s);
            // di notte le luci di navigazione a intervalli irregolari: 0,3 acceso, 0,2 spento, 0,7 acceso, 0,4 spento, 0,2 acceso, 0,6 spento…
            if (o.notte) {
                const double q = std::fmod(da, 2.4);
                c.luci = q < 0.3 || (q >= 0.5 && q < 1.2) || (q >= 1.6 && q < 1.8);
            }
            if (dalla_cabina(c, vero, o).visto) c.sul_posto = true;   // qui: «dalla cabina si è visto almeno una volta»
            // S4, la causa più frequente (1978, 1983): la manovra dell'intercettato, mentre gli si fa il segnale, letta come fuga
            if (std::abs(angolo(prb - c.prua_segnale)) > ns_.fuga_segnale_gradi) {
                c.rollio_gesto = 0.0;
                riga_caccia(c, p, vero, t, o, std::string(c.serie1 > 1 ? "serie 1, ripetuta" : "serie 1") + ": davanti a sinistra, dondola le ali, «seguimi»", "IL CACCIA DAVANTI A SINISTRA DONDOLA LE ALI");
                rifiuta(c, p, t, "vira via mentre gli si fa il segnale: letto come fuga", ", VIRA VIA, SE NE VA");
                break;
            }
            if (da > ns_.dondolio_s) {
                c.rollio_gesto = 0.0;
                const std::string gesto = std::string(c.serie1 > 1 ? "serie 1, ripetuta" : "serie 1") + (c.lento ? ": passandogli accanto a sinistra (circuito a ippodromo: l'altro è più lento della sua velocità minima), dondola le ali" : ": davanti a sinistra, dondola le ali") +
                                          (o.notte ? " e lampeggia le luci a intervalli irregolari" : "") + ", «seguimi»" +
                                          (c.patto ? "" : " (e sul canale di soccorso: FOLLOW, FOLLOW)");
                const std::size_t prima = verbale_.size();
                riga_caccia(c, p, vero, t, o, gesto, o.notte ? "LE LUCI D'UN CACCIA DAVANTI A SINISTRA DONDOLANO E LAMPEGGIANO" : "IL CACCIA DAVANTI A SINISTRA DONDOLA LE ALI");
                if (c.sul_posto && verbale_.size() > prima && !verbale_.back().visto) verbale_.back().visto = verbale_.back().capito = true, verbale_.back().perche.clear(), fatti_.back().visibile = true;
                c.atto = Atto::attesa, c.t_atto = t, c.sul_posto = false;
            }
            break;
        }
        case Atto::attesa:
            tieni(ns_.davanti_m, -ns_.davanti_lato_m, ns_.davanti_su_m, 20.0);
            if (std::abs(angolo(prb - c.prua_segnale)) > ns_.fuga_segnale_gradi && !p.risposto) {
                rifiuta(c, p, t, "vira via dopo il segnale: letto come fuga", ", VIRA VIA, SE NE VA");
            } else if (p.risposto) {
                c.atto = Atto::guida, c.t_atto = t;   // la risposta è arrivata mentre dondolava
            } else if (t - c.t_atto > ns_.attesa_s) {
                if (c.serie1 < (c.patto ? ns_.serie1_patto : ns_.serie1_nato) && c.lento) {
                    c.atto = Atto::davanti, c.t_atto = t, c.sul_posto = false;   // 0.84.2: la rifà al prossimo passaggio
                } else if (c.serie1 < (c.patto ? ns_.serie1_patto : ns_.serie1_nato)) {
                    c.atto = Atto::dondola, c.t_atto = t, c.sul_posto = false;
                    c.prua_segnale = prb;
                    ++c.serie1;
                    if (!c.patto) frase("SOCCORSO", false, c.nominativo + ", FOLLOW, FOLLOW", EventoRadio::intercetta);
                } else {
                    nota_verbale(c, p, t, "nessuna risposta alla serie 1: comincia lo stesso la virata lenta verso " + campo.nome);
                    c.atto = Atto::guida, c.t_atto = t;
                }
            }
            break;
        case Atto::guida: {
            // avuta la risposta (o esaurita l'attesa): virata lenta in piano verso il campo, alla quota e alla velocità dell'altro
            if (c.lento) {
                // 0.84.2 (nota 2 della tavola): chi guida un aereo più lento non può stargli davanti: fa i circuiti a ippodromo lungo la rotta
                // verso il campo e dondola le ali a ogni passaggio. «Seguire» qui è prendere quella rotta
                const double rotta = std::atan2(campo.x - vero.x, campo.y - vero.y) / G;
                const double accanto = ippodromo(c, vero, rotta, -ns_.ippodromo_lato_m, ns_.davanti_su_m, dt);
                c.rollio_gesto = accanto < 1.0 ? ns_.dondolio_gradi * std::sin(2.0 * std::numbers::pi * t / ns_.dondolio_periodo_s) : 0.0;
                if (giudica(std::abs(angolo(prb - rotta)) < ns_.segue_gradi, false, "non prende la rotta che gli si indica")) break;
                if (std::hypot(campo.x - vero.x, campo.y - vero.y) < ns_.circuito_m) {
                    c.atto = Atto::circuito, c.t_atto = t, c.sul_posto = false, c.sorvolo = false, c.rollio_gesto = 0.0;
                    const double lungo = (c.x - campo.x) * std::sin(campo.pista_deg * G) + (c.y - campo.y) * std::cos(campo.pista_deg * G);
                    c.stacco_prua = lungo >= 0.0 ? campo.pista_deg + 180.0 : campo.pista_deg;
                    if (!c.patto) frase("SOCCORSO", false, c.nominativo + ", DESCEND, DESCEND", EventoRadio::intercetta);
                }
                break;
            }
            const double dc = std::hypot(campo.x - c.x, campo.y - c.y), pr = c.prua * G;
            const double dietro = -((vero.x - c.x) * std::sin(pr) + (vero.y - c.y) * std::cos(pr));
            const double v_guida = std::clamp(vb + (ns_.davanti_m - dietro) / 10.0, v_min, k.tas_ms);
            // lontano dal campo tiene la quota che ha; poi scende piano (non più di 8 m/s: chi lo segue deve poterlo fare) verso la quota del circuito
            // tiene la quota che ha finché la planata verso il circuito chiede meno del 4%; poi scende, mai più di 15 m/s: chi lo segue deve poterlo fare
            const double zq = campo.z + ns_.circuito_quota_m, pendenza = (c.z - zq) / std::max(dc - ns_.circuito_m, 1500.0);
            const double quota = pendenza > 0.04 ? std::max(zq, c.z - std::min(pendenza * c.v, 15.0) * 6.0) : c.z;
            // il campo dentro il cerchio della sua virata lenta non lo raggiungerebbe mai: prima si allontana dritto, poi vira
            const double verso_campo = std::atan2(campo.x - c.x, campo.y - c.y) / G, raggio = c.v * c.v / (G0 * std::tan(ns_.guida_gradi * G));
            const bool troppo_vicino = dc < 2.2 * raggio && std::abs(angolo(verso_campo - c.prua)) > 50.0;
            muovi(c, troppo_vicino ? c.prua : verso_campo, quota, v_guida, ns_.guida_gradi, dt);
            const double scarto = std::abs(angolo(prb - c.prua));
            const bool segue = d < ns_.segue_m && scarto < ns_.segue_gradi;
            // fuga, se è lui ad aver cambiato strada rispetto a quando gli si è fatto il segnale; se va dritto per la sua, semplicemente non segue
            if (giudica(segue, std::abs(angolo(prb - c.prua_segnale)) > ns_.fuga_segnale_gradi && scarto > ns_.fuga_gradi && d > ns_.segue_m, "non segue")) break;
            if (dc < ns_.circuito_m) {
                c.atto = Atto::circuito, c.t_atto = t, c.sul_posto = false, c.sorvolo = false;
                // il verso d'atterraggio: quello che ha davanti
                const double lungo = (c.x - campo.x) * std::sin(campo.pista_deg * G) + (c.y - campo.y) * std::cos(campo.pista_deg * G);
                c.stacco_prua = lungo >= 0.0 ? campo.pista_deg + 180.0 : campo.pista_deg;
                if (!c.patto) frase("SOCCORSO", false, c.nominativo + ", DESCEND, DESCEND", EventoRadio::intercetta);
            }
            break;
        }
        case Atto::circuito: {
            // serie 3: gira sopra l'aerodromo, abbassa il carrello, sorvola la pista nel senso d'atterraggio; di notte coi fari accesi fissi
            // anche qui aspetta chi lo segue: se resta indietro rallenta, fino alla velocità col carrello fuori
            const double pr_c = c.prua * G, dietro_c = -((vero.x - c.x) * std::sin(pr_c) + (vero.y - c.y) * std::cos(pr_c));
            const double zq = campo.z + ns_.circuito_quota_m, v_c = c.sorvolo ? v_min * 1.3 : std::clamp(vb + (ns_.davanti_m - dietro_c) / 10.0, v_min * 1.1, k.tas_ms * 0.7);
            const double ux = std::sin(c.stacco_prua * G), uy = std::cos(c.stacco_prua * G);
            c.carrello = true;
            if (o.notte) c.faro = true;
            const double scende = std::max(zq, c.z - 90.0);   // non più di 15 m/s
            if (!c.sorvolo) {
                // si porta sull'asse della pista mirando a un punto dell'asse due chilometri e mezzo più avanti di dov'è lui: ci arriva allineato
                const double lungo = (c.x - campo.x) * ux + (c.y - campo.y) * uy, lato = std::abs((c.x - campo.x) * uy - (c.y - campo.y) * ux);
                const double mira = std::min(lungo + 2500.0, 3000.0);
                muovi(c, std::atan2(campo.x + ux * mira - c.x, campo.y + uy * mira - c.y) / G, scende, v_c, 30.0, dt);
                const bool in_quota = c.z < zq + 120.0;
                if (lungo > -2500.0 && lungo < 0.0 && lato < 400.0 && in_quota) c.sul_posto = true;   // allineato, basso, in corto finale: da qui la fotografia
                // passato lungo, o alto, o storto: gira e ripassa nell'altro verso
                if (lungo > 3500.0) c.stacco_prua = std::fmod(c.stacco_prua + 180.0, 360.0), c.sul_posto = false;
                if ((lungo > 0.0 && lato < 800.0 && in_quota) || t - c.t_atto > 480.0) {
                    c.sorvolo = true;
                    p.t_serie3 = t;
                    riga_caccia(c, p, vero, t, o, "serie 3: col carrello giù sorvola la pista di " + campo.nome + " nel senso d'atterraggio" + (o.notte ? ", coi fari accesi fissi" : "") + ", «atterra qui»" + (c.patto ? "" : " (e sul canale di soccorso: YOU LAND, YOU LAND)"),
                                "IL CACCIA HA IL CARRELLO GIÙ SOPRA LA PISTA");
                    if (!c.patto) frase("SOCCORSO", false, c.nominativo + ", YOU LAND, YOU LAND", EventoRadio::intercetta);
                }
            } else {
                // poi gira sopra il campo e lo guarda atterrare
                const double brg = std::atan2(c.x - campo.x, c.y - campo.y) / G, r = std::hypot(c.x - campo.x, c.y - campo.y);
                muovi(c, brg + 90.0 + std::clamp((r - ns_.circuito_raggio_m) / ns_.circuito_raggio_m, -1.0, 1.0) * 45.0, scende, v_c, 40.0, dt);
            }
            const bool sul_campo = std::hypot(vero.x - campo.x, vero.y - campo.y) < ns_.via_dal_campo_m;
            if (giudica(sul_campo, false, "si allontana dal campo")) break;
            if (p.t_serie3 >= 0.0 && t - p.t_serie3 > ns_.circuito_s * (p.emergenza ? 3.0 : 1.0) + p.pazienza_s) rifiuta(c, p, t, "gira sul campo e non atterra: letto come rifiuto", ", NON ATTERRA");
            break;
        }
        case Atto::avvisi: {
            if (!c.patto) {
                c.atto = Atto::fianco;
                break;
            }
            // gli avvisi del Patto (S5): per un caccia il primo è il cannone davanti al muso, non i razzi (1958, 1964, 1983); poi una seconda
            // raffica, e solo allora l'ordine. Di notte, se il reparto non ha i traccianti, i colpi non si vedono (1983)
            if (p.avvisi >= 2 && !p.negato) tieni(-CODA_M, 0.0, 0.0, 40.0);
            else tieni(ns_.fase2_avanti_m + 30.0, -ns_.fase2_lato_m, 0.0, 40.0);
            if (p.t_permesso < 0.0) p.t_permesso = t;
            if (t < p.t_permesso || t < p.t_avviso || d > 2500.0) break;
            const std::uint64_t n = static_cast<std::uint64_t>(p.avvisi) + 1;
            if (p.avvisi < 2) {
                const bool senza = o.notte && caso(static_cast<std::uint64_t>(p.numero) + 31, 7) < ns_.p_senza_traccianti;
                const std::string che = p.avvisi == 0 ? "raffica d'avvertimento davanti al muso" : "seconda raffica, di sbarramento";
                FattoCaccia f{FattoCaccia::Tipo::raffica, t, c.nominativo, che + (senza ? " (di notte, senza traccianti)" : ""), p.id_vero};
                f.visibile = !senza, f.cabina = "TRACCIANTI DAVANTI A NOI";
                fatti_.push_back(std::move(f));
                frase("GCI_PATTO", true, c.nominativo + (p.avvisi == 0 ? ", LAVORO AUTORIZZO, RAFFICA DAVANTI AL MUSO" : ", RAFFICA, DAVANTI"));
                if (senza) frase("GCI_PATTO", false, c.nominativo + ", HO SPARATO DAVANTI, NON REAGISCE");
                if (lui) {
                    RigaVerbale r;
                    r.t = t, r.patto = true, r.chi = c.nominativo, r.gesto = che;
                    r.visto = r.capito = !senza;
                    if (senza) r.perche = "di notte, senza traccianti, i colpi non si vedono (come nel 1983)";
                    verbale_.push_back(std::move(r));
                }
                ++p.avvisi;
                p.t_avviso = t + AVVISO_S + AVVISO_PIU_S * ritardi_patto_.sposta(caso(static_cast<std::uint64_t>(p.numero), n));
            } else if (intruso && !guerra_) {
                // contro un aereo della NATO, in pace, l'ordine dall'alto non arriva (32 §6): lo si accompagna fuori
                if (!p.negato) {
                    p.negato = true;
                    frase("GCI_PATTO", true, c.nominativo + ", FUOCO NON AUTORIZZATO, ACCOMPAGNALO AL CONFINE");
                    fatti_.push_back({FattoCaccia::Tipo::scorta, t, c.nominativo, "da terra: fuoco non autorizzato, lo accompagna al confine", p.id_vero});
                    c.atto = Atto::fianco;
                }
            } else if (!p.fuoco_ordinato) {
                // come alla 0.84.0: l'ordine una volta sola, e da lì le armi vere (app/patto), se la catena lo permette
                p.fuoco_ordinato = true;
                ++p.avvisi;
                frase("GCI_PATTO", true, c.nominativo + ", DISTRUGGA");
                fatti_.push_back({FattoCaccia::Tipo::fuoco, t, c.nominativo, "ordine di fuoco: non ha seguito i segnali né risposto alle raffiche", p.id_vero});
                nota_verbale(c, p, t, "da terra l'ordine di fuoco: non ha seguito i segnali né risposto alle due raffiche");
            }
            break;
        }
        case Atto::fianco:
            tieni(ns_.fase1_avanti_m, -ns_.fase1_lato_m, ns_.fase1_su_m, 40.0);
            break;
    }
    // --- la terra del Patto, mentre lo si guida: cerca chi sa (S2). Coi tempi del permesso, 1–3 minuti ---
    if (c.fase == Fase::scorta && c.patto && lui && p.decisione == 0 && p.t_terra >= 0.0 && t >= p.t_terra && (c.atto == Atto::guida || c.atto == Atto::circuito)) {
        if (terra_sa_ && !p.emergenza) {
            // dentro la finestra della sortita chi decide trova chi sa: «è dei nostri». Il capo lo lascia con la serie 2
            p.decisione = 1;
            p.aperta = false;
            frase("GCI_PATTO", true, "RIENTRATE, È DEI NOSTRI. NESSUN RAPPORTO");
            fatti_.push_back({FattoCaccia::Tipo::richiamo, t, "KRUG", "è dei nostri: i caccia rientrano", p.id_vero});
            stacca(c, p, vero, t, o, p.senza_risposta ? "Da terra: «è dei nostri». Ha seguito senza rispondere: non è stato toccato, ma la terra ci ha messo di più" : "Da terra: «è dei nostri». Chi ha risposto e seguito non è stato toccato");
            tutti_a_casa();
        } else {
            p.decisione = 2;
            frase("GCI_PATTO", true, c.nominativo + ", NESSUNO NE SA NIENTE, PORTALO A TERRA A " + campo.nome);
            nota_verbale(c, p, t, std::string("la terra non trova chi sa (") + (p.emergenza ? "ha segnalato emergenza" : "fuori dalla finestra della sortita, o in esercitazione, o in crisi") + "): portarlo a terra a " + campo.nome);
        }
    }
}

}  // namespace prizrak
