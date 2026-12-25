// Le pagine degli MFD coi loro tasti e l'ingrandimento delle zone del cockpit (nodo 7; concept 02 §4.3, telaio §4.1).
//
// Ogni pagina si disegna su una griglia di 128×90 a fosforo 5×7, come nelle tavole C1 e C2; nell'MFD si copia uguale, a
// pieno schermo ogni pixel diventa 5×5 (4×4 fino alla 1.10.0). L'ingrandimento a 2× raddoppia i pixel già disegnati, quindi vale per ogni zona.
// Pagine e livelli non toccano la simulazione: un tasto che agisce sui sistemi diventa un comando del passo (laser, baie,
// campo, asservimento), come se fosse arrivato dal suo tasto.

#include <array>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>

#include "grafica/tela.hpp"
#include "tavolo.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

#include "morse.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
constexpr int PAGINE = 5;   // quelle dell'MFD sinistro
constexpr int PAGINE_D = 5;  // dell'MFD destro che PAG fa girare; alla lista dei bersagli si arriva dal tasto BER

// il nome corto d'un radar per le righe della pagina RCS: «AN/MPQ-57 HPI» → «HPI», «AN/TPS-43E» → «TPS-43E»
std::string sigla_radar(const std::string& nome) {
    if (const auto k = nome.rfind(' '); k != std::string::npos) return nome.substr(k + 1);
    if (const auto k = nome.rfind('/'); k != std::string::npos) return nome.substr(k + 1);
    return nome;
}

}  // namespace

std::string VoloProva::orologio(double t) const {
    const int s = static_cast<int>(ora_partenza_ + t);
    char b[16];
    std::snprintf(b, sizeof b, "%02d:%02d:%02d", (s / 3600) % 24, (s / 60) % 60, s % 60);
    return b;
}

void VoloProva::segna(const std::string& testo) {
    if (nastro_acceso_) segni_.push_back({nastro_s_, tempo(), testo});
}

// --- i comandi ---

bool VoloProva::mfd_pieno(int mfd) const { return ingr_.livello == 3 && ingr_.zona == (mfd == 0 ? "mfd_s" : "mfd_d"); }

void VoloProva::disegna_mfd_pieno(Tela& t, const Posa& a, double az, double el, const StrumentiVolo& s) {
    const int n = mfd_pieno(0) ? 0 : 1;
    t.riempi(blocco::NERI);
    cockpit_.disegna_fasce(t, PIENO_SU, PIENO_GIU, s.tasti_mfd[n], n == 0 ? blocco::HUD : blocco::AMBRA);
    if (n == 1 && pagina_[1] == TV) {
        disegna_torretta(t, PIENO_IMMAGINE, a, az, el);
        disegna_bordi_torretta(t, az, el);
    }
    else if (n == 0 && pagina_[0] == CART) disegna_mfd_carta(t, PIENO_PAGINA, a);
    else disegna_pagina(t, PIENO_PAGINA, n, a);
    // accanto: i dati di volo, le stesse colonne del frontale, e l'altro MFD
    cockpit_.disegna_zona(t, "volo", PIENO_VOLO, s);
    cockpit_.disegna_zona(t, "quadro_motori", PIENO_MOTORI, s);
    cockpit_.disegna_zona(t, "striscia_pieno", PIENO_STRISCIA, s);
    if (notte_ && uv_ == 0)
        for (int y = PIENO_VOLO.y; y < TELA.h; ++y)
            for (int x = PIENO_VOLO.x; x < TELA.w; ++x)
                if (BAYER4[y & 3][x & 3] < 14) t.pixel(x, y, blocco::NERI);
    disegna_altro_mfd(t, 1 - n, a, az, el, s);
}

void VoloProva::indietro() {
    if (ingr_.livello == 3) {
        ingr_.livello = 2;
    } else if (ingr_.livello == 2) {
        ingr_ = {};
    }
}

void VoloProva::ingrandisci(const std::string& zona, int x, int y) {
    ComandiBanco c;
    applica(azione_ingrandisci(geometria_, stato_interfaccia(geometria_, false, false), zona, x, y), c);
}

void VoloProva::premi_tasto_mfd(int mfd, int tasto, ComandiBanco& c) {
    if (mfd == 0) {
        // MFD sinistro: i tasti in alto scelgono la pagina; in basso la carta ha le sue regolazioni, MENU va avanti
        if (tasto == PIAN && pagina_[0] == PIAN) piano_elenco_ = !piano_elenco_;   // di nuovo PIAN: carta o elenco
        if (tasto == SAU && pagina_[0] == SAU) comando_suolo();                    // di nuovo SAU, che qui si chiama SUO: l'inseguimento del terreno
        // di nuovo RCS: il radar meteo; e di nuovo, si torna. Dalla 0.78 fra i due c'è la pagina ВОЗД., la lista aria: RCS, MET, ВОЗД., RCS
        const bool aria = regole_.sensori_078 && sensori_dati_;
        if (tasto == RCS && (pagina_[0] == RCS || pagina_[0] == MET || pagina_[0] == VOZD)) {
            pagina_[0] = pagina_[0] == RCS ? MET : pagina_[0] == MET && aria ? VOZD : RCS;
            irst_sposta_ = false;
            vozd_menu_ = 0;
            return;
        }
        // 1.3.0 (regola fascicolo_107): CART di nuovo, il fascicolo del bersaglio, se la sortita ne ha uno; e di nuovo, la carta
        if (tasto == CART && regole_.fascicolo_107 && (pagina_[0] == FASC || (pagina_[0] == CART && fasc_.c_e))) {
            pagina_[0] = pagina_[0] == CART ? FASC : CART;
            carta_sposta_ = false;
            return;
        }
        if (tasto <= SAU) {
            pagina_[0] = tasto;
            carta_sposta_ = false;
            return;
        }
        if (pagina_[0] == FASC) {
            fasc_tasto(tasto);
            return;
        }
        if (pagina_[0] == VOZD) {
            tasto_aria(tasto);
            return;
        }
        // spostando la carta i tasti in basso sono le quattro direzioni
        if (carta_sposta_) {
            if (tasto == 5) sposta_carta(-1, 0);
            if (tasto == 6) sposta_carta(1, 0);
            if (tasto == 7) sposta_carta(0, 1);
            if (tasto == 8) sposta_carta(0, -1);
            if (tasto == 9) carta_sposta_ = false;
            return;
        }
        const bool circ = cerchio_o_ippodromo();
        switch (pagina_[0]) {
            case CART:
                if (tasto == 5) carta_minacce_ = !carta_minacce_;
                if (tasto == 6) {
                    if (carta_off_[0] != 0.0 || carta_off_[1] != 0.0) centra_carta();
                    else carta_sposta_ = true;
                }
                if (tasto == 7) carta_km_ = std::max(carta_km_ / 2.0, 10.0);
                if (tasto == 8) carta_km_ = std::min(carta_km_ * 2.0, 80.0);
                if (tasto == 9) pagina_[0] = (pagina_[0] + 1) % PAGINE;
                break;
            case NAV:
                if (tasto == 5) fix_navigazione();
                if (tasto == 6) nav_radio_ = !nav_radio_;
                if (nav_radio_ && tasto == 7) radio_campo_ = (radio_campo_ + 1) % 8;
                if (nav_radio_ && (tasto == 8 || tasto == 9)) {
                    // il campo col cursore: la fonte, le tre cifre dei kHz dell'ARK, il canale dell'RSBN
                    const int verso = tasto == 8 ? 1 : -1;
                    if (radio_campo_ == 0) fonte_fix_ = (fonte_fix_ + N_FONTI + verso) % N_FONTI;
                    else if (radio_campo_ == 4) rsbn_canale_ = (rsbn_canale_ - 1 + rsbn_canali_ + verso) % rsbn_canali_ + 1;
                    else if (radio_campo_ == 6) posizioni_["canale"] = (radio_preimpostato() + 20 + verso) % 20;
                    else if (radio_campo_ == 7) gon_modo_ = (gon_modo_ + 3 + verso) % 3;
                    else if (radio_campo_ <= 3) ark_khz_ = std::clamp(ark_khz_ + verso * (radio_campo_ == 1 ? 100 : radio_campo_ == 2 ? 10 : 1), ark_min_khz_, ark_max_khz_);
                }
                if (!nav_radio_ && tasto == 9) pagina_[0] = (pagina_[0] + 1) % PAGINE;
                break;
            case PIAN:
                if (tasto == 5) zoom_carta_piano(1);
                if (tasto == 6) zoom_carta_piano(-1);
                if (tasto == 7) scegli_prossimo_selezionabile();
                if (tasto == 8) {
                    // TOG se c'è un punto scelto; altrimenti sposta la carta, o la riporta al centro
                    if (selezionato_ >= 0) togli_scelto();
                    else if (piano_mosso_) centra_carta();
                    else carta_sposta_ = true;
                }
                if (tasto == 9) diretto_al_selezionato();
                break;
            case MET:
                tasto_radar_meteo(tasto);
                break;
            case SAU:
                if (tasto == 5) comando_rotta();
                if (tasto == 6) c.circuito = true;
                if (tasto == 7) {
                    // in cerchio il tasto sceglie che cosa regolano + e −; altrimenti la quota: inserita, o via
                    if (circ) cerchio_regola_ = (cerchio_regola_ + 1) % (ippodromo_.attivo ? 4 : 3);
                    else if (aereo_.modo_sau() == ModoSau::quota) aereo_.sau(ModoSau::spento);
                    else if (aereo_.modo_sau() == ModoSau::rotta) {
                        const double q = aereo_.quota_impostata();
                        aereo_.sau(ModoSau::quota);
                        aereo_.quota_impostata(q);
                    } else {
                        aereo_.sau(ModoSau::quota);
                    }
                }
                if (tasto == 8 || tasto == 9) {
                    const int verso = tasto == 8 ? 1 : -1;
                    if (!circ || cerchio_regola_ == CERCHIO_QUOTA) cambia_quota(verso);
                    else if (cerchio_regola_ == CERCHIO_RAGGIO) cambia_raggio(verso);
                    else if (ippodromo_.attivo) {
                        Ippodromo k = ippodromo_;
                        if (cerchio_regola_ == CERCHIO_VERSO) k.verso = verso;
                        else k.lunghezza = std::clamp(k.lunghezza + verso * 1000.0, 4000.0, 40000.0);
                        cambia_ippodromo(k);
                    } else {
                        aereo_.circuito_verso(verso);
                    }
                }
                break;
            default:
                if (tasto == 9) pagina_[0] = (pagina_[0] + 1) % PAGINE;
                break;
        }
        return;
    }
    if (tasto == 9) {   // PAG, in ogni pagina
        // 1.2.0: col «Rakurs» a bordo, dopo STAT la pagina RIC
        if (pagina_[1] == STAT && rakurs_a_bordo()) {
            pagina_[1] = RIC;
            return;
        }
        pagina_[1] = pagina_[1] >= BERS ? TV : (pagina_[1] + 1) % PAGINE_D;
        return;
    }
    switch (pagina_[1]) {
        case TV:
            if (tasto == 0) cambia_canale();
            // il termico ha un campo solo: lì questo tasto è la polarità
            if (tasto == 1) {
                if (canale_ir()) ir_nero_caldo_ = !ir_nero_caldo_;
                else c.campo_ciclo = true;
            }
            if (tasto == 2) c.asservire = true;
            if (tasto == 6) pagina_[1] = BERS;
            if (tasto == 7) c.aggancio = true;
            if (tasto == 3) c.laser = true;
            if (tasto == 4) pagina_[1] = ARMA;
            if (tasto == 5) pagina_[1] = REG;
            if (tasto == 8) pagina_[1] = STAT;
            break;
        case BERS:
            if (tasto == 0) cambia_filtro();
            if (tasto == 1) scorri_lista(-1);
            if (tasto == 2) scorri_lista(1);
            if (tasto == 3) asservi_a_scelto();
            if (tasto == 4) pagina_[1] = TV;
            if (tasto == 5) bersaglio_scelto_ = -1;
            if (tasto == 6) pagina_[1] = FOTO;
            if (tasto == 7) c.segna_punto = true;
            break;
        case FOTO:
            if (tasto == 1) scorri_lista(-1);
            if (tasto == 2) scorri_lista(1);
            if (tasto == 3) asservi_a_scelto();
            if (tasto == 4) pagina_[1] = BERS;
            break;
        case CONF:
            if (tasto == 0) c.flap_giu = true;
            if (tasto == 1) c.flap_su = true;
            if (tasto == 2) c.carrello = true;
            if (tasto == 3) freno_fisso_ = !freno_fisso_;
            if (tasto == 4) pagina_[1] = STAT;
            if (tasto == 5) conf_struttura_ = !conf_struttura_;
            break;
        case STAT:
            if (tasto == 8) {
                pagina_[1] = CONF;
                break;
            }
            if (stat_avionica_ && tasto <= 4) {
                // sulla pagina AVI i tasti in alto sono gli interruttori: quale, e dentro o fuori
                if (tasto == 0) avi_scelto_ = (avi_scelto_ + Avionica::N_INTERRUTTORI - 1) % Avionica::N_INTERRUTTORI;
                if (tasto == 1) avi_scelto_ = (avi_scelto_ + 1) % Avionica::N_INTERRUTTORI;
                if (tasto == 2) avionica_.interruttore(static_cast<Avionica::Apparato>(avi_scelto_));
                if (tasto == 3) avi_lancette_ = !avi_lancette_;
                break;
            }
            if (tasto == 0 || tasto == 1) sistemi_.interruttore_motore(tasto, aereo_);
            if (tasto == 2 || tasto == 3) sistemi_.scarica_estintore(tasto - 2, aereo_);
            if (tasto == 4) sistemi_.isola_serbatoi(aereo_);
            if (tasto == 5) pagina_[1] = TV;
            if (tasto == 6) stat_sagoma_ = !stat_sagoma_, stat_avionica_ = false;
            if (tasto == 7) stat_avionica_ = !stat_avionica_;
            break;
        case ARMA:
            if (tasto == 1) c.baie = true;
            if (tasto == 4) pagina_[1] = TV;
            if (regole_.aggancio_076) {
                // 0.76: la stazione dopo (come il selettore STAZ.), il modo di sgancio, la spoletta, ВЗРЫВ–НЕВЗРЫВ, il modo del cannone, ВПУ, ВОЗД.–ЗЕМЛЯ
                const ArmaScelta a = arma_scelta();
                const bool libera = a.v && (a.v->d.tipo == TipoArma::bomba || a.v->d.tipo == TipoArma::frenata);
                if (tasto == 0) posizioni_["staz"] = (stazione() + 1) % 4;
                if (tasto == 2 && libera) modo_sgancio_ = (modo_sgancio_ + 1) % 4;
                if (tasto == 2 && regole_.guidate_077 && a.v && famiglia(a.v->d) == Famiglia::tv) comando_agg_arma();   // 0.77: AGG. ARMA
                if (tasto == 3 && libera && std::find(a.v->d.sp.modi.begin(), a.v->d.sp.modi.end(), "ritardata") != a.v->d.sp.modi.end()) ritardata_ = !ritardata_;
                if (tasto == 5 && libera) inerte_ = !inerte_;
                if (tasto == 6) modo_cannone_ = (modo_cannone_ + 1) % 3;
                if (tasto == 7) {
                    vpu_ = !vpu_;
                    annota(vpu_ ? "ВПУ INSERITO: CANNONE PRONTO TRA 10 S" : "ВПУ DISINSERITO");
                }
                if (tasto == 8) aria_ = !aria_;
            }
            break;
        case LASER:
            // 0.77: C− e C+ cambiano il codice del laser, K1–K5
            if (regole_.guidate_077 && (tasto == 0 || tasto == 1)) {
                codice_laser_ = (codice_laser_ - 1 + (tasto == 0 ? 4 : 1)) % 5 + 1;
                annota("CODICE LASER K" + std::to_string(codice_laser_));
            }
            if (tasto == 2) {
                laser_auto_ = !laser_auto_;
                if (!laser_auto_ && laser_da_auto_) c.laser = true;   // disinserito mentre l'aveva acceso lui: si spegne
            }
            if (tasto == 4) c.laser = true;
            if (tasto == 5) cambia_termico();
            break;
        case RIC:   // 1.2.0 (regola rakurs_106): i comandi del «Rakurs»
            rakurs_tasto(tasto);
            break;
        case REG:
            if (tasto == 0 && !registratore_acceso()) annota("REG: LA LEVA REG. È GIÙ, IL REGISTRATORE È SPENTO");
            else if (tasto == 0 && nastro_s_ < NASTRO_MAX_S) nastro_acceso_ = !nastro_acceso_;
            if (tasto == 1) segna("SEGNO");
            // 1.1.0 (regola fkp_105): l'automatico del ФКП, acceso o spento
            if (tasto == 3 && regole_.fkp_105) {
                fkp_.automatico = !fkp_.automatico;
                annota(fkp_.automatico ? "ФКП AUTOMATICO: SCATTA CON LA TORRETTA ASSERVITA O AGGANCIATA" : "ФКП AUTOMATICO SPENTO: SCATTA SOLO COL TASTO E ALLO SPARO");
            }
            break;
        default: break;
    }
}

double VoloProva::arrivo_stimato(const Punto& p) const {
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double v_suolo = std::hypot(v[0], v[1]);
    return v_suolo > 1.0 ? tempo() + std::hypot(p.x - s.x, p.y - s.y) / v_suolo : -1.0;
}

std::string VoloProva::indicatore_punto(bool& fuori_tempo) const {
    fuori_tempo = false;
    if (rotta_.empty()) return "";
    const auto guida = punto_guida();   // in RIT la base, senza tempo sul piano
    if (!guida) return "FINE";
    const Punto& p = *guida;
    const double arrivo = arrivo_stimato(p);
    if (arrivo < 0.0 || p.tempo_s < 0.0) return p.nome + " --:--";
    const double scarto = arrivo - p.tempo_s;
    fuori_tempo = std::abs(scarto) > 30.0;   // come la pagina NAV
    return p.nome + (scarto < 0.0 ? " -" : " +") + minuti_secondi(std::abs(scarto));
}

void VoloProva::comandi_interfaccia(ComandiBanco& c) {
    // Da qui i punti dello schermo diventano azioni (nodo 110, 1.6.0; docs/14 §2.3), ognuna dove fino alla 1.5.1 si usava il clic: l'interprete
    // legge lo stato di quel momento, dopo il blocco, Esc, la vista e il tasto dello stesso passo. Un nastro dalla 1.6.0 porta le azioni già fatte; uno
    // di prima ha i punti, e si leggono con la geometria congelata
    using Azione = AzioneInterfaccia::Tipo;
    azione_ = azione_carta_ = {};
    const GeometriaClic& g = c.punti_nastro ? geometria_nastro_640() : geometria_;
    const bool gia = static_cast<bool>(c.azione);
    if (c.blocco_appunti) blocco_aperto_ = !blocco_aperto_;
    // il blocco sta sopra a tutto: i clic lì sopra sono suoi
    if (gia && (c.azione.tipo == Azione::blocco_foglio || c.azione.tipo == Azione::blocco_spunta)) {
        azione_ = c.azione;
        applica(azione_, c);
        c.azione = {};
    } else if (!gia && c.clic.tipo == ClicSchermo::Tipo::sinistro && blocco_aperto_ && clic_sul_blocco(g, stato_interfaccia(g, c.punti_nastro, false), c.clic.x, c.clic.y, azione_)) {
        applica(azione_, c);
        c.clic = {};
    }
    if (c.indietro) indietro();
    if (c.togli_punto) togli_scelto();
    if (c.azione_carta) azione_carta_ = c.azione_carta;
    else if (c.carta_dx != 0 || c.carta_dy != 0) azione_carta_ = azione_della_carta(g, stato_interfaccia(g, c.punti_nastro, false), c.carta_dx, c.carta_dy);
    applica(azione_carta_, c);
    if (carta_segue_) carta_.centra(aereo_.stato().x, aereo_.stato().y), carta_640_.centra(aereo_.stato().x, aereo_.stato().y);
    if (c.pagina_stato) {
        pagina_[1] = STAT;
        mfd_attivo_ = 1;
    }
    // lo stesso tasto riporta dalla vista laterale a quella frontale
    if (!c.vista.empty()) scegli_vista(c.vista == vista_ && c.vista.starts_with("fianco") ? "frontale" : c.vista);
    if (vista_ == "esterna") return;
    if (c.mfd_attivo) mfd_attivo_ = 1 - mfd_attivo_;
    // su un MFD muto i tasti non fanno niente; quelli in alto sulla pagina STAT sono interruttori veri, e reggono
    if (c.mfd_tasto >= 0) suono("click_tasto", 0.5);
    if (c.mfd_tasto >= 0 && (avionica_.funziona(mfd_attivo_ == 0 ? Avionica::mfd_sinistro : Avionica::mfd_destro) || (mfd_attivo_ == 1 && pagina_[1] == STAT && c.mfd_tasto <= 4)))
        premi_tasto_mfd(mfd_attivo_, c.mfd_tasto, c);
    if (c.azione) azione_ = c.azione;
    else if (c.clic.tipo != ClicSchermo::Tipo::nessuno && !gia) azione_ = azione_del_clic(g, stato_interfaccia(g, c.punti_nastro, c.clic.tipo == ClicSchermo::Tipo::sinistro), c.clic);
    else return;
    applica(azione_, c);
}

StatoInterfaccia VoloProva::stato_interfaccia(const GeometriaClic& g, bool dal_nastro, bool con_le_manette) const {
    StatoInterfaccia s;
    s.vista = vista_;
    s.pagina = pagina_[0] == CART ? StatoInterfaccia::PaginaCarta::cart : pagina_[0] == PIAN && !piano_elenco_ ? StatoInterfaccia::PaginaCarta::piano : StatoInterfaccia::PaginaCarta::altra;
    s.livello = ingr_.livello, s.zona = ingr_.zona, s.u = ingr_.u, s.v = ingr_.v;
    s.carta = dal_nastro ? &carta_640_ : &carta_;
    s.carta_segue = carta_segue_;
    if (s.pagina == StatoInterfaccia::PaginaCarta::piano) griglia_piano(s.piano_cx, s.piano_cy, s.piano_scala, g.mfd.piano_w, g.mfd.piano_h);
    s.carta_km = carta_km_, s.carta_off = carta_off_;
    s.blocco_aperto = blocco_aperto_, s.blocco_foglio = blocco_foglio_;
    s.manetta_presa = manetta_presa_, s.punto_preso = punto_preso_ >= 0 || punto_mosso_;
    if (con_le_manette) {
        const StrumentiVolo q = strumenti();
        for (int i = 0; i < 2; ++i) s.manette.postbruciatore[i] = q.postbruciatore[i], s.manette.manetta[i] = q.manetta[i];
    }
    // le tabelle d'allora valgono solo per i punti di un nastro d'allora: chi riprende un nastro vecchio clicca sui pannelli di adesso
    s.correzioni_0801 = regole_.correzioni_0801, s.pannelli_0831 = regole_.pannelli_0831 || !dal_nastro;
    return s;
}

void VoloProva::applica(const AzioneInterfaccia& a, ComandiBanco& c) {
    using Azione = AzioneInterfaccia::Tipo;
    switch (a.tipo) {
        case Azione::nessuna: return;
        case Azione::tasto:
            mfd_attivo_ = a.parte;
            suono("click_tasto", 0.5);   // lo stesso scatto del tasto premuto dalla tastiera
            premi_tasto_mfd(a.parte, a.n, c);
            return;
        case Azione::comando: {
            Cockpit::ComandoPannello p;
            if (!Cockpit::tipo_comando(a.id, p.tipo)) return;
            p.id = a.id, p.valore = a.a, p.parte = a.parte;
            // dove sta adesso sullo schermo: per l'evidenza, e per il cartellino di uno strumento che si legge
            const StrumentiVolo q = strumenti();
            const GeometriaClic::PosizioneManette m{{q.postbruciatore[0], q.postbruciatore[1]}, {q.manetta[0], q.manetta[1]}};
            p.r = geometria_.rettangolo_comando(vista_, a.id, a.parte, &m);
            const double x = p.r.x + a.u * static_cast<double>(p.r.w), y = p.r.y + a.v * static_cast<double>(p.r.h);
            const Rettangolo &so = ingr_.sorgente, &fi = ingr_.finestra;
            const bool dentro = ingr_.livello == 2 && x >= so.x && y >= so.y && x < so.x + so.w && y < so.y + so.h;
            lettura_x_ = static_cast<int>(std::floor(dentro ? fi.x + (x - so.x) * 2.0 : x));
            lettura_y_ = static_cast<int>(std::floor(dentro ? fi.y + (y - so.y) * 2.0 : y));
            usa_comando_pannello(p, c);
            if (p.r.w == 0) premuto_fino_ = 0;   // in questa vista quel comando non si vede più: niente da evidenziare
            return;
        }
        case Azione::ingrandisci: {
            Ingrandimento q{a.id, a.n, a.u, a.v, {}, {}};
            if (!geometria_.finestra(vista_, a.id, a.u, a.v, q.sorgente, q.finestra)) return;
            if (a.id == "mfd_s" || a.id == "mfd_d") mfd_attivo_ = a.id == "mfd_d" ? 1 : 0;
            ingr_ = std::move(q);
            return;
        }
        case Azione::indietro: indietro(); return;
        case Azione::manetta:
            c.volo.manetta_analogica = true;
            c.volo.manetta = a.a;
            return;
        case Azione::rilascia:
            rilascia_piano();
            manetta_presa_ = false;
            return;
        case Azione::piano_clic: clic_piano(a.a, a.b, a.c); return;
        case Azione::piano_trascina: trascina_piano(a.a, a.b); return;
        case Azione::piano_sposta:
            piano_cx_ = a.a, piano_cy_ = a.b;
            piano_mosso_ = true;
            return;
        case Azione::carta:
            carta_segue_ = a.segue;
            for (VistaCarta* v : {&carta_, &carta_640_}) {
                v->imposta(a.n, a.a, a.b);
                if (carta_segue_) v->centra(aereo_.stato().x, aereo_.stato().y);
            }
            return;
        case Azione::carta_mfd: carta_off_ = {a.a, a.b}; return;
        case Azione::blocco_foglio: blocco_foglio_ = a.n; return;
        case Azione::blocco_spunta: {
            bool& v = spunte_[static_cast<std::size_t>(a.n)];
            v = !v;
            return;
        }
    }
}

std::string VoloProva::aiuto(int mfd, int tasto) const {
    // che cosa fa ogni tasto, pagina per pagina: lo stesso ordine di premi_tasto_mfd e tasti_mfd
    const char* cosa = "";
    bool nel_gioco = true;
    const auto futuro = [&](const char* s) {
        cosa = s;
        nel_gioco = false;
    };
    if (mfd == 0) {
        static const char* PAGINE_S[5] = {pagina_[0] == CART && regole_.fascicolo_107 && fasc_.c_e ? "CARTA; DI NUOVO: IL FASCICOLO DEL BERSAGLIO" : pagina_[0] == FASC ? "TORNA ALLA CARTA" : "CARTA: ROTTA, RADAR, SCIA, MISSILI, LINEA DI MIRA", "NAVIGAZIONE: PROSSIMO PUNTO, DISTANZA, ORARI",
                                          "PIANO DI VOLO: LA CARTA DEL TRAGITTO, CHE SI CAMBIA; DI NUOVO: L'ELENCO DEGLI ORARI",
                                          "FIRMA RADAR: PER SETTORE E VERSO I RADAR VICINI", pagina_[0] == SAU ? "RELYEF, CHE EMETTE: SEGUE IL SUOLO, O IL DIRETTORE A SAU SPENTO; GIRA FRA MORBIDA, DURA, SPENTO" : "AUTOPILOTA SAU: ROTTA, CERCHIO, QUOTA"};
        const bool circ = cerchio_o_ippodromo();
        if (tasto >= 0 && tasto < 5) cosa = PAGINE_S[tasto];
        else if (pagina_[0] == NAV && tasto == 5) cosa = "DICE AL CALCOLATORE DOVE SEI, DALLA FONTE SCELTA: A VISTA, RSBN O ARK";
        else if (pagina_[0] == NAV && tasto == 6) cosa = nav_radio_ ? "TORNA ALLA ROTTA" : "LE RADIO DI NAVIGAZIONE: FARI, RSBN E ARK";
        else if (pagina_[0] == NAV && nav_radio_ && tasto == 7) cosa = "IL CAMPO DA CAMBIARE: LA FONTE DEL FIX, LE CIFRE DEI KHZ, IL CANALE; POI I FARI DEGLI ALTRI; LA VHF; INFINE IL GONIOMETRO";
        else if (pagina_[0] == NAV && nav_radio_ && (tasto == 8 || tasto == 9)) cosa = tasto == 8 ? "AUMENTA IL CAMPO COL CURSORE" : "DIMINUISCE IL CAMPO COL CURSORE";
        else if (pagina_[0] == FASC && fasc_st_.sposta) cosa = tasto == 9 ? "FINE DELLO SPOSTAMENTO: IL RIFERIMENTO RESTA DOV'È" : "SPOSTA IL RIFERIMENTO DI SEI PUNTI";
        else if (pagina_[0] == FASC && tasto == 5) cosa = "LA SOTTOPAGINA DOPO: CARTA, FOTO, SCHEMA, SAGOME, CRITERI";
        else if (pagina_[0] == FASC && fasc_st_.sotto == FASC_FOTO && tasto >= 6) {
            static const char* FOTO_F[4] = {"IL SATELLITE O LO SCHIZZO D'AGENTE, COI GIORNI E LA QUALITÀ", "RUOTA IL RIFERIMENTO DI 15°: NON SI ALLINEA DA SOLO",
                                            "LA SCALA: ×1, ×2, ×4", "I TASTI SPOSTANO IL RIFERIMENTO"};
            cosa = FOTO_F[tasto - 6];
        } else if (pagina_[0] == FASC && fasc_st_.sotto == FASC_CRITERI && tasto >= 6) {
            static const char* CRIT_F[4] = {"LA RIGA SOPRA", "LA RIGA SOTTO", "SPUNTA IL CRITERIO VISTO, O DICHIARA: È LUI, UN'ESCA, NON È LUI. LA VERITÀ AL DEBRIEFING",
                                            "TOGLIE TUTTE LE SPUNTE"};
            cosa = CRIT_F[tasto - 6];
        }
        else if (carta_sposta_) cosa = tasto == 9 ? "FINE DELLO SPOSTAMENTO: LA CARTA RESTA DOV'È" : "SPOSTA LA CARTA DI UN QUARTO";
        else if (pagina_[0] == CART) {
            if (tasto == 5) cosa = "MOSTRA O NASCONDE LE PORTATE DEI RADAR";
            else if (tasto == 6) cosa = carta_off_[0] != 0.0 || carta_off_[1] != 0.0 ? "RIPORTA LA CARTA SULL'AEREO" : "I TASTI SPOSTANO LA CARTA; COL DESTRO TENUTO SI TRASCINA";
            else if (tasto == 7) cosa = "AVVICINA LA CARTA, FINO A 10 KM DI LATO";
            else if (tasto == 8) cosa = "ALLONTANA LA CARTA, FINO A 80 KM DI LATO";
            else if (tasto == 9) cosa = "LA PAGINA SUCCESSIVA";
        } else if (pagina_[0] == PIAN) {
            if (tasto == 5) cosa = "AVVICINA LA CARTA; COL DESTRO TENUTO SI TRASCINA";
            else if (tasto == 6) cosa = "ALLONTANA LA CARTA, FINO A TUTTO IL TRAGITTO";
            else if (tasto == 7) cosa = "SCEGLIE IL PUNTO SUCCESSIVO DELLA ROTTA";
            else if (tasto == 8) cosa = selezionato_ >= 0 ? "TOGLIE IL PUNTO SCELTO; B E L'USCITA RESTANO" : piano_mosso_ ? "RIPORTA LA CARTA SUL TRAGITTO" : "I TASTI SPOSTANO LA CARTA; COL DESTRO TENUTO SI TRASCINA";
            else if (tasto == 9) cosa = "VOLA DIRETTI AL PUNTO SCELTO";
        } else if (pagina_[0] == SAU) {
            if (tasto == 5) cosa = "SEGUE I PUNTI DEL PIANO ALLA QUOTA IMPOSTATA; IL TERRENO LO GUARDA SOLO COL RELYEF";
            else if (tasto == 6) cosa = "CERCHIO ATTORNO AL PUNTO DOVE LA TORRETTA È AGGANCIATA, O AL PUNTO DI ROTTA; POI IPPODROMO; POI SPENTO";
            else if (tasto == 7 && circ) cosa = ippodromo_.attivo ? "SCEGLIE CHE COSA REGOLANO + E −: RAGGIO, QUOTA, VERSO O LUNGHEZZA" : "SCEGLIE CHE COSA REGOLANO + E −: RAGGIO, QUOTA O VERSO";
            else if (tasto == 7) cosa = "TIENE LA QUOTA DI ADESSO, ALI LIVELLATE";
            else if (tasto == 8 && circ && cerchio_regola_ == CERCHIO_RAGGIO) cosa = "RAGGIO: 500 M IN PIÙ, FINO A 20 KM";
            else if (tasto == 9 && circ && cerchio_regola_ == CERCHIO_RAGGIO) cosa = "RAGGIO: 500 M IN MENO, FINO A 1 KM";
            else if (tasto == 8 && circ && cerchio_regola_ == CERCHIO_LUNGHEZZA) cosa = "GAMBE: 1 KM IN PIÙ, FINO A 40 KM";
            else if (tasto == 9 && circ && cerchio_regola_ == CERCHIO_LUNGHEZZA) cosa = "GAMBE: 1 KM IN MENO, FINO A 4 KM";
            else if (tasto == 8 && circ && cerchio_regola_ == CERCHIO_VERSO) cosa = "GIRA IN SENSO ORARIO";
            else if (tasto == 9 && circ && cerchio_regola_ == CERCHIO_VERSO) cosa = "GIRA IN SENSO ANTIORARIO";
            else if (tasto == 8) cosa = "QUOTA IMPOSTATA: 100 M IN PIÙ";
            else if (tasto == 9) cosa = "QUOTA IMPOSTATA: 100 M IN MENO";
        } else if (tasto == 9) {
            cosa = "LA PAGINA SUCCESSIVA";
        }
    } else if (tasto == 9) {
        cosa = rakurs_a_bordo() ? "LA PAGINA SUCCESSIVA: TV, ARMA, LASER, REG, STAT, RIC" : "LA PAGINA SUCCESSIVA: TV, ARMA, LASER, REG, STAT";
    } else {
        switch (pagina_[1]) {
            case ARMA:
                if (regole_.aggancio_076) {
                    if (tasto == 0) cosa = "LA STAZIONE DOPO: B1, B2, LATERALI, CANNONE (COME IL SELETTORE STAZ.)";
                    else if (tasto == 1) cosa = "APRE O CHIUDE LE BAIE (2,5 S); APERTE, AUMENTANO LA FIRMA";
                    else if (tasto == 2) cosa = "BOMBE LIBERE E FRENATE: UNA, DUE, QUATTRO O TUTTE, UNA OGNI 0,1 S";
                    else if (tasto == 3) cosa = "SPOLETTA: ISTANTANEA (МГН) O RITARDATA (ЗАМ), SE LA BOMBA LA HA";
                    else if (tasto == 4) cosa = "TORNA ALLA PAGINA TV";
                    else if (tasto == 5) cosa = "ВЗРЫВ: ARMATE; НЕВЗРЫВ: CADONO INERTI";
                    else if (tasto == 6) cosa = "MODO DEL CANNONE: ОТСЕЧКА 15 COLPI, АВТ FINO A 3/4, УЧЕБ. 7";
                    else if (tasto == 7) cosa = "ВПУ: IL CANNONE ALIMENTATO, PRONTO 10 S DOPO";
                    else if (tasto == 8) cosa = "ВОЗД.–ЗЕМЛЯ: LA MIRA DEL CANNONE IN ARIA O A TERRA";
                    break;
                }
                if (tasto == 0) cosa = "SIETE SU QUESTA PAGINA: L'ARMA SCELTA E LA ZONA DI LANCIO";
                else if (tasto == 1) cosa = "APRE O CHIUDE LE BAIE (2,5 S); APERTE, AUMENTANO LA FIRMA";
                else if (tasto == 2) futuro("LA SALVA DI BOMBE");
                else if (tasto == 3) futuro("L'AGGANCIO DEL BERSAGLIO");
                else if (tasto == 4) cosa = "TORNA ALLA PAGINA TV";
                break;
            case LASER:
                if (tasto == 0 || tasto == 1) futuro("IL CAMBIO DI CODICE DEL LASER");
                else if (tasto == 2) cosa = "LASER DA SOLO: ACCESO A T−12 S, SPENTO QUANDO LE BOMBE SONO CADUTE";
                else if (tasto == 3) futuro("IL TELEMETRO");
                else if (tasto == 5) cosa = "ACCENDE O SPEGNE IL RAFFREDDAMENTO DEL TERMICO: 5 MIN PER L'IMMAGINE, 25 MIN DI GAS PER TUTTA LA SORTITA";
                else if (tasto == 4) cosa = "ACCENDE O SPEGNE IL LASER SUL PUNTO GUARDATO: 40 S, POI 60 S A RAFFREDDARE";
                break;
            case CONF:
                if (tasto == 0) cosa = "FLAP, UNA TACCA GIÙ";
                else if (tasto == 1) cosa = "FLAP, UNA TACCA SU";
                else if (tasto == 2) cosa = "CARRELLO SU O GIÙ: 8 S. LIMITI 500 E 550 KM/H";
                else if (tasto == 3) cosa = "AEROFRENO: RESTA APERTO FINCHÉ NON RIPREMI";
                else if (tasto == 4) cosa = "TORNA ALLA PAGINA DELLO STATO";
                else if (tasto == 5) cosa = "LE ZONE DELLA STRUTTURA: CARICO E STADIO, E LA FATICA DI QUESTA MACCHINA";
                break;
            case STAT:
                if (tasto == 8) cosa = "FLAP, CARRELLO E AEROFRENO: DOVE SONO E I COMANDI";
                else if (tasto == 0 || tasto == 1) cosa = "ACCESO: LO SPEGNE. SPENTO: PROVA A RIACCENDERLO, 15 S, SOPRA 350 KM/H E SOTTO 10 KM";
                else if (tasto == 2 || tasto == 3) cosa = "UNA SCARICA SOLA SUL SUO MOTORE: PRIMA SPEGNETELO, O DI RADO BASTA";
                else if (tasto == 6) cosa = stat_sagoma_ ? "PASSA ALL'ELENCO COI VALORI" : "PASSA ALLA SAGOMA DELL'AEREO";
                else if (tasto == 7) cosa = stat_avionica_ ? "TORNA ALLA CELLULA E AI MOTORI" : "PASSA A CORRENTE E APPARATI";
                else if (stat_avionica_ && tasto <= 1) cosa = "SPOSTA IL CURSORE FRA GLI APPARATI";
                else if (stat_avionica_ && tasto == 2) cosa = "SPEGNE O RIACCENDE L'APPARATO COL CURSORE";
                else if (stat_avionica_ && tasto == 3) cosa = avi_lancette_ ? "TORNA AGLI APPARATI" : "PITOT, PRESA STATICA, GIROSCOPIO, ACCELEROMETRO, BUSSOLA";
                else if (tasto == 4) cosa = "CHIUDE I SERBATOI CHE PERDONO: SMETTONO, E QUEL CHE RESTA DENTRO NON SI USA PIÙ";
                else if (tasto == 5) cosa = "TORNA ALLA PAGINA TV";
                break;
            case BERS:
                if (tasto == 0) cosa = "IL TIPO: TUTTI, SAM, RADAR, BASI, AEROPORTI, CENTRALI";
                else if (tasto == 1 || tasto == 2) cosa = "SCORRE LA LISTA, DAL PIÙ VICINO";
                else if (tasto == 3) cosa = "ASSERVE LA TORRETTA A DOVE LA LISTA DICE CHE STA: CON ERRORE, VA CORRETTA A VISTA E AGGANCIATA";
                else if (tasto == 4) cosa = "TORNA ALLA PAGINA TV";
                else if (tasto == 5) cosa = "NESSUN BERSAGLIO SCELTO";
                else if (tasto == 6) cosa = "LA FOTO D'ARCHIVIO DELLO SCELTO";
                else if (tasto == 7) cosa = "SEGNA DOVE GUARDA LA TORRETTA: VA SULLE CARTE E NELLA LISTA";
                break;
            case FOTO:
                if (tasto == 1 || tasto == 2) cosa = "SCORRE LA LISTA, DAL PIÙ VICINO";
                else if (tasto == 3) cosa = "ASSERVE LA TORRETTA A DOVE LA LISTA DICE CHE STA";
                else if (tasto == 4) cosa = "TORNA ALLA LISTA";
                break;
            case RIC:   // 1.2.0
                if (tasto == 0) cosa = "PANORAMICA: SCELTA E SPENTA; CON AUTO RIPRENDE SOLO SOPRA I PUNTI B";
                else if (tasto == 1) cosa = "OBLIQUA 1000 MM: SCELTA E SPENTA; VUOLE QUOTA E ALI LIVELLATE";
                else if (tasto == 2) cosa = "IL LATO DELL'OBLIQUA: DESTRA O SINISTRA";
                else if (tasto == 3) cosa = "IR A RIGHE: SCELTO E SPENTO; DI NOTTE, FRA 200 E 1000 M";
                else if (tasto == 4) cosa = "ELINT: ASCOLTA I RADAR E NE DICE SOLO IL LATO; LA POSIZIONE ESCE DALL'ANALISI A TERRA";
                else if (tasto == 5) cosa = "APRE O CHIUDE LE FINESTRELLE (1 S): APERTE, LA FIRMA DA SOTTO SALE";
                else if (tasto == 6) cosa = "AUTO: I SENSORI SCELTI RIPRENDONO SOPRA I PUNTI B DEL PIANO, E LE FINESTRELLE SI APRONO DA SÉ";
                else if (tasto == 7) cosa = "TORNA ALLA PAGINA TV";
                break;
            case REG:
                if (tasto == 0) cosa = "FA PARTIRE O FERMA IL NASTRO DA 20 MINUTI";
                else if (tasto == 1) cosa = "METTE UN SEGNO SUL NASTRO";
                else if (tasto == 2) futuro("IL RIAVVOLGIMENTO");
                else if (tasto == 3 && regole_.fkp_105) cosa = "ACCENDE O SPEGNE L'AUTOMATICO DEL ФКП: OGNI 1,75 S ASSERVITA, OGNI SECONDO AGGANCIATA";
                break;
            default:   // TV
                if (tasto == 0) cosa = canale_ == Canale::bl ? "PASSA AL TERMICO, CHE VA ACCESO PRIMA DALLA PAGINA LASER" : canale_ == Canale::ir ? "TORNA ALLA TV, CHE DI NOTTE È CIECA" : "PASSA ALLA BASSA LUMINOSITÀ, PER LA NOTTE: DI GIORNO SI ACCECA";
                else if (tasto == 1) cosa = "CAMBIA IL CAMPO: ×1, ×3,5, ×16";
                else if (tasto == 2) cosa = "RIPORTA LA TORRETTA A RIPOSO: AVANTI E 20° IN BASSO";
                else if (tasto == 3) cosa = "ACCENDE O SPEGNE IL LASER SUL PUNTO GUARDATO: 40 S, POI 60 S A RAFFREDDARE";
                else if (tasto == 4) cosa = "VA ALLA PAGINA ARMA";
                else if (tasto == 5) cosa = "VA ALLA PAGINA DEL REGISTRATORE";
                else if (tasto == 6) cosa = "LA LISTA DEI BERSAGLI CARICATA PRIMA DEL VOLO";
                else if (tasto == 7) cosa = punto_ ? "SGANCIA: LA TORRETTA RESTA FERMA DOV'È" : "AGGANCIA IL PUNTO DEL TERRENO CHE GUARDA; ANCHE F4 O IL 5 DEL TASTIERINO";
                else if (tasto == 8) cosa = "VA ALLA PAGINA DELLO STATO DEL MEZZO: DANNI, MOTORI, IDRAULICA, CARBURANTE";
                break;
        }
    }
    if (*cosa == '\0') return "";
    const auto e = tasti_mfd(mfd)[static_cast<std::size_t>(tasto)];
    std::string s = (e.lungo.empty() ? e.testo : e.lungo) + ": ";
    if (!nel_gioco) return s + cosa + " NON C'È ANCORA";
    s += cosa;
    // la tastiera: 1…5 in alto, 6…0 in basso, sull'MFD attivo
    s += " · TASTO " + std::to_string((tasto + 1) % 10);
    if (mfd != mfd_attivo_) s += " DOPO M";
    return s;
}

std::string VoloProva::aiuto_al_puntatore() const {
    int mfd = 0, tasto = -1;
    if (puntatore_.x < 0 || puntatore_.fermo_s < AIUTO_DOPO_S || vista_ == "esterna") return "";
    const StatoInterfaccia st = stato_interfaccia(geometria_, false, false);
    if (tasto_sotto(geometria_, st, puntatore_.x, puntatore_.y, mfd, tasto)) return aiuto(mfd, tasto);
    if (ingr_.livello == 3) return "";
    int x = puntatore_.x, y = puntatore_.y;
    punto_in_sorgente(geometria_, st, x, y);
    const StrumentiVolo sv = strumenti();
    const auto cp = cockpit_.comando_sotto(vista_, x, y, &sv);
    if (cp.id.empty()) return aiuto_pannello(cockpit_.pannello_sotto(vista_, x, y));
    return cp.tipo == Cockpit::TipoElemento::strumento ? testo_strumento(cp.id) : aiuto_comando(cp.id);
}

void VoloProva::disegna_aiuto(Tela& t) {
    // la lettura chiesta col clic resta qualche secondo, e segue lo strumento; se no l'aiuto a puntatore fermo
    const bool fissa = lettura_fissa() && (ingr_.livello != 3);
    const std::string testo = fissa ? lettura(lettura_id_) : aiuto_al_puntatore();
    if (testo.empty()) return;
    const int px = fissa ? lettura_x_ : puntatore_.x, py = fissa ? lettura_y_ : puntatore_.y;
    // a capo per parole, sul cartellino; sopra il puntatore, dentro lo schermo
    constexpr int LARGHEZZA = 200;
    std::vector<std::string> righe;
    std::string riga;
    for (std::size_t p = 0; p <= testo.size();) {
        const std::size_t q = std::min(testo.find(' ', p), testo.size());
        const std::string parola = testo.substr(p, q - p);
        const std::string prova = riga.empty() ? parola : riga + " " + parola;
        if (!riga.empty() && b7_.misura(prova) > LARGHEZZA) {
            righe.push_back(riga);
            riga = parola;
        } else {
            riga = prova;
        }
        p = q + 1;
    }
    if (!riga.empty()) righe.push_back(riga);
    int w = 0;
    for (const auto& r : righe) w = std::max(w, b7_.misura(r));
    w += 10;
    const int h = static_cast<int>(righe.size()) * 10 + 7;
    const int x = std::clamp(px - w / 2, 2, LARGHEZZA_TELA - w - 2);
    const int y = py - h - 8 >= 2 ? py - h - 8 : py + 14;
    t.rettangolo_pieno(x, y, w, h, blocco::NERI);
    t.cornice(x, y, w, h, blocco::AMBRA + 6);
    for (std::size_t i = 0; i < righe.size(); ++i) b7_.disegna(t, x + 5, y + 4 + static_cast<int>(i) * 10, righe[i], blocco::NERI + 7);
}

std::array<EtichettaMfd, 10> VoloProva::tasti_mfd(int mfd) const {
    std::array<EtichettaMfd, 10> e;
    // le scritte stanno sul tubo: spento lui, spente loro
    if (!avionica_.funziona(mfd == 0 ? Avionica::mfd_sinistro : Avionica::mfd_destro)) return e;
    if (mfd == 0) {
        static const char* SU[5] = {"CART", "NAV", "PIAN", "RCS", "SAU"};
        for (int i = 0; i < 5; ++i) e[static_cast<std::size_t>(i)] = {SU[i], i == pagina_[0] ? 2 : 1, ""};
        const ModoSau modo = aereo_.modo_sau();
        const bool circ = cerchio_o_ippodromo();
        if (carta_sposta_ && (pagina_[0] == CART || pagina_[0] == PIAN)) {
            e[5] = {"OVE", 1, "OVEST"};
            e[6] = {"EST", 1, ""};
            e[7] = {"NOR", 1, "NORD"};
            e[8] = {"SUD", 1, ""};
            e[9] = {"FIN", 2, "FINE"};
            return e;
        }
        if (pagina_[0] == FASC) {
            // 1.3.0: il fascicolo del bersaglio. PAG gira le sottopagine; sulla FOTO la fonte, la rotazione, la scala e lo spostamento; sui CRITERI
            // su, giù, la spunta o la dichiarazione della riga, e via le spunte
            e[CART] = {"FAS", 2, "FASCICOLO DEL BERSAGLIO"};
            if (!fasc_.c_e) return e;
            const StatoFasc& s = fasc_st_;
            if (s.sposta) {
                e[5] = {"OVE", 1, "OVEST"};
                e[6] = {"EST", 1, ""};
                e[7] = {"NOR", 1, "NORD"};
                e[8] = {"SUD", 1, ""};
                e[9] = {"FIN", 2, "FINE"};
                return e;
            }
            e[5] = {"PAG", 1, "SOTTOPAGINA"};
            if (s.sotto == FASC_FOTO) {
                e[6] = {s.fonte == 0 ? "SAT" : "AGE", 2, s.fonte == 0 ? "SATELLITE" : "SCHIZZO D'AGENTE"};
                e[7] = {"ROT", s.ruota != 0 ? 2 : 1, "RUOTA"};
                e[8] = {"SCA", s.scala != 0 ? 2 : 1, "SCALA"};
                e[9] = {"SPO", 1, "SPOSTA"};
            } else if (s.sotto == FASC_CRITERI) {
                const int n = static_cast<int>(fasc_.classe.criteri.size());
                e[6] = {"SU", 1, ""};
                e[7] = {"GIÙ", 1, ""};
                e[8] = s.riga < n ? EtichettaMfd{"SPU", 1, "SPUNTA"} : EtichettaMfd{"DIC", 2, "DICHIARA"};
                e[9] = {"AZZ", s.spunte != 0 ? 1 : 0, "AZZERA LE SPUNTE"};
            }
            return e;
        }
        if (pagina_[0] == VOZD) {
            // la lista aria (0.78): il filtro, la finestra dell'IRST, la traccia dopo, l'aggancio; FIN sposta la finestra coi primi quattro
            e[RCS] = {"ВОЗ", 2, "ВОЗД.: LISTA ARIA"};
            const bool rb = radar_c_e();   // 0.80: tre menu, MEN gira
            if (rb && vozd_menu_ == 2) {
                e[5] = {"MOD", rb_modo_ == ModoRadar::snp ? 2 : 1, "MODO DEL RADAR: ОБЗ, СНП"};
                e[6] = {"SEC", 1, "SETTORE"};
                e[7] = {"BAR", 1, "BARRE"};
                e[8] = {"PAS", 1, "PASSAGGIO IRST ↔ RADAR"};
                e[9] = {"MEN", 2, "MENU: LISTA"};
                return e;
            }
            if (irst_sposta_) {
                e[5] = {"AZ-", 1, "FINESTRA A SINISTRA"};
                e[6] = {"AZ+", 1, "FINESTRA A DESTRA"};
                e[7] = {"EL+", 1, "FINESTRA SU"};
                e[8] = {"EL-", 1, "FINESTRA GIÙ"};
                e[9] = rb ? EtichettaMfd{"MEN", 2, "MENU: RADAR"} : EtichettaMfd{"FIN", 2, "FINE"};
                return e;
            }
            e[5] = {"FIL", filtro_aria_ != ARIA_TUTTI ? 2 : 1, "FILTRO"};
            e[6] = {"SET", 1, "FINESTRA DELL'IRST"};
            e[7] = {"SEL", 1, "SCEGLI"};
            e[8] = {"AGG", irst_.agganciata() || (rb && radar_bordo_.agganciata()) ? 2 : 1, "AGGANCIO"};
            e[9] = rb ? EtichettaMfd{"MEN", 1, "MENU: FINESTRA DI RICERCA, RADAR"} : EtichettaMfd{"FIN", 1, "SPOSTA LA FINESTRA"};
            return e;
        }
        if (pagina_[0] == MET) {
            e[RCS] = {"MET", 2, "RADAR METEO"};
            e[5] = {"MOD", radar_meteo_emette() ? 2 : 1, "MODO"};
            e[6] = {"SCA", 1, "SCALA"};
            e[7] = {"T+", 1, "TILT +"};
            e[8] = {"T-", 1, "TILT −"};
            e[9] = {"SET", rm_stretto_ ? 2 : 1, "SETTORE"};
            return e;
        }
        if (pagina_[0] == NAV) {
            e[5] = {"FIX", 1, "CORREGGE LA POSIZIONE"};
            e[6] = nav_radio_ ? EtichettaMfd{"NAV", 1, "NAVIGAZIONE"} : EtichettaMfd{"RAD", 1, "RADIO"};
            if (nav_radio_) {
                e[7] = {"CAM", 1, "CAMPO"};
                e[8] = {"+", 1, ""};
                e[9] = {"−", 1, ""};
                return e;
            }
        }
        if (pagina_[0] == CART) {
            e[5] = {"MIN", carta_minacce_ ? 2 : 1, ""};
            e[6] = carta_off_[0] != 0.0 || carta_off_[1] != 0.0 ? EtichettaMfd{"CEN", 2, "CENTRA"} : EtichettaMfd{"SPO", 1, "SPOSTA"};
            e[7] = {"+", carta_km_ > 10.0 ? 1 : 0, ""};
            e[8] = {"−", carta_km_ < 80.0 ? 1 : 0, ""};
        } else if (pagina_[0] == PIAN) {
            // qui i tasti servono tutti alla carta: DIR al posto di MENU; le pagine si scelgono coi tasti in alto
            e[5] = {"+", piano_zoom_ < PIANO_ZOOM_MAX ? 1 : 0, ""};
            e[6] = {"−", piano_zoom_ > 0 ? 1 : 0, ""};
            e[7] = {"SEL", selezionato_ >= 0 ? 2 : 1, "SCEGLI"};
            if (selezionato_ >= 0) e[8] = {"TOG", punto_modificabile(selezionato_) ? 1 : 0, "TOGLI"};
            else e[8] = piano_mosso_ ? EtichettaMfd{"CEN", 2, "CENTRA"} : EtichettaMfd{"SPO", 1, "SPOSTA"};
            e[9] = {"DIR", selezionato_ >= 0 ? 1 : 0, "DIRETTO"};
            return e;
        } else if (pagina_[0] == SAU) {
            const bool regola = circ || modo == ModoSau::quota || modo == ModoSau::rotta;
            e[SAU] = suolo_attivo_ ? EtichettaMfd{suolo_dura_ ? "DUR" : "MOR", 2, suolo_dura_ ? "SUOLO, DURA" : "SUOLO, MORBIDA"} : EtichettaMfd{"SUO", 1, "SUOLO"};
            e[5] = {"ROT", modo == ModoSau::rotta && !ippodromo_.attivo ? 2 : 1, "ROTTA"};
            e[6] = ippodromo_.attivo ? EtichettaMfd{"IPP", 2, "IPPODROMO"} : EtichettaMfd{"CIR", circ ? 2 : 1, "CERCHIO"};
            if (circ && cerchio_regola_ == CERCHIO_RAGGIO) {
                e[7] = {"RAG", 2, "REGOLA: RAGGIO"};
                e[8] = {"R+", 1, "RAGGIO +"};
                e[9] = {"R-", 1, "RAGGIO −"};
            } else if (circ && cerchio_regola_ == CERCHIO_VERSO) {
                e[7] = {"VER", 2, "REGOLA: VERSO"};
                const int gira = ippodromo_.attivo ? ippodromo_.verso : aereo_.circuito().verso;
                e[8] = {"ORA", gira >= 0 ? 2 : 1, "ORARIO"};
                e[9] = {"ANT", gira < 0 ? 2 : 1, "ANTIORARIO"};
            } else if (ippodromo_.attivo && cerchio_regola_ == CERCHIO_LUNGHEZZA) {
                e[7] = {"LUN", 2, "REGOLA: LUNGHEZZA"};
                e[8] = {"L+", 1, "LUNGHEZZA +"};
                e[9] = {"L-", 1, "LUNGHEZZA −"};
            } else {
                e[7] = circ ? EtichettaMfd{"QUO", 2, "REGOLA: QUOTA"} : EtichettaMfd{"QUO", modo == ModoSau::quota ? 2 : 1, "QUOTA"};
                e[8] = {"Q+", regola || suolo_attivo_ ? 1 : 0, "QUOTA +"};
                e[9] = {"Q-", regola || suolo_attivo_ ? 1 : 0, "QUOTA −"};
            }
            return e;
        }
        e[9] = {"MENU", 1, ""};
        return e;
    }
    static const char* ZOOM[CAMPI_TV] = {"×1", "×3,5", "×16"};
    const bool baie = baie_aperte_ || baie_moto_ > 0.0;
    switch (pagina_[1]) {
        case ARMA:
            if (regole_.aggancio_076) return etichette_arma_076();
            e[0] = {"ARMA", 2, ""};
            e[1] = {"BAIA", baie ? 2 : 1, ""};
            e[2] = {"SAL", 0, "SALVA"};
            e[3] = {"AGG", 0, "AGGANCIO"};
            e[4] = {"TV", 1, ""};
            break;
        case LASER:
            e[0] = {"C-", regole_.guidate_077 ? 1 : 0, "CODICE −"};
            e[1] = {"C+", regole_.guidate_077 ? 1 : 0, "CODICE +"};
            e[2] = {"AUTO", laser_auto_ ? 2 : 1, ""};
            e[3] = {"TEL", 0, "TELEMETRO"};
            e[4] = {"DES", laser_ ? 2 : 1, "DESIGNA"};
            e[5] = {"IR", ir_acceso_ ? 2 : 1, "TERMICO"};
            break;
        case CONF:
            e[0] = {"FL+", 1, "FLAP GIÙ"};
            e[1] = {"FL-", 1, "FLAP SU"};
            e[2] = {"CAR", carrello_giu_ ? 2 : 1, "CARRELLO"};
            e[3] = {"AER", freno_fisso_ ? 2 : 1, "AEROFRENO"};
            e[4] = {"STAT", 1, "STATO"};
            e[5] = conf_struttura_ ? EtichettaMfd{"CONF", 1, "CONFIGURAZIONE"} : EtichettaMfd{"STRU", struttura_.a_riposo() ? 1 : 2, "STRUTTURA"};
            break;
        case STAT:
            e[8] = {"CONF", 1, "CONFIGURAZIONE"};
            for (int i = 0; i < 2; ++i) {
                const bool acceso = aereo_.motore_acceso(i);
                e[static_cast<std::size_t>(i)] = {"MOT" + std::to_string(i + 1), acceso ? 2 : aereo_.motore_grippato(i) || sistemi_.motore(i).bruciato ? 0 : 1, "MOTORE " + std::to_string(i + 1)};
                const auto& mo = sistemi_.motore(i);
                e[static_cast<std::size_t>(i + 2)] = {"EST" + std::to_string(i + 1), !mo.estintore ? 0 : mo.fuoco ? 2 : 1, "ESTINTORE " + std::to_string(i + 1)};
            }
            e[4] = {"ISOL", sistemi_.c_e_perdita() ? 2 : 0, "ISOLA"};
            e[5] = {"TV", 1, ""};
            e[6] = stat_sagoma_ ? EtichettaMfd{"ELE", 1, "ELENCO"} : EtichettaMfd{"SAG", 1, "SAGOMA"};
            if (stat_avionica_) {
                e[0] = {"PREC", 1, ""};
                e[1] = {"SUCC", 1, ""};
                e[2] = {"INT", avionica_.inserito(static_cast<Avionica::Apparato>(avi_scelto_)) ? 1 : 2, "INTERRUTTORE"};
                e[3] = avi_lancette_ ? EtichettaMfd{"APP", 1, "APPARATI"} : EtichettaMfd{"LAN", 1, "LANCETTE"};
                e[4] = {};
            }
            e[7] = stat_avionica_ ? EtichettaMfd{"CEL", 1, "CELLULA"} : EtichettaMfd{"AVI", avionica_.attenzione() || avionica_.grave() ? 2 : 1, "AVIONICA"};
            break;
        case BERS:
            e[0] = {"FIL", 1, "FILTRO"};
            e[1] = {"SU", 1, ""};
            e[2] = {"GIU", 1, ""};
            e[3] = {"VAI", bersaglio_scelto_ >= 0 ? 1 : 0, "ASSERVE"};
            e[4] = {"TV", 1, ""};
            e[5] = {"ANN", bersaglio_scelto_ >= 0 ? 1 : 0, "ANNULLA"};
            e[6] = {"FOT", bersaglio_scelto_ >= 0 ? 1 : 0, "FOTO"};
            e[7] = {"SEG", torretta_fuori() ? 1 : 0, "SEGNA"};
            break;
        case FOTO:
            e[1] = {"SU", 1, ""};
            e[2] = {"GIU", 1, ""};
            e[3] = {"VAI", bersaglio_scelto_ >= 0 ? 1 : 0, "ASSERVE"};
            e[4] = {"BER", 1, ""};
            break;
        case RIC: {   // 1.2.0 (regola rakurs_106)
            const auto sc = [&](SensoreRakurs s) { return rakurs_.scelto[static_cast<std::size_t>(s)] ? 2 : 1; };
            e[0] = {"PAN", sc(SensoreRakurs::panoramica), "PANORAMICA"};
            e[1] = {"OBL", sc(SensoreRakurs::obliqua), "OBLIQUA"};
            e[2] = {rakurs_.lato > 0 ? "DES" : "SIN", 1, rakurs_.lato > 0 ? "DESTRA" : "SINISTRA"};
            e[3] = {"IR", sc(SensoreRakurs::ir), "IR A RIGHE"};
            e[4] = {"ELI", sc(SensoreRakurs::elint), "ELINT"};
            e[5] = {"FIN", rakurs_.finestrelle > 0.0 ? 2 : rakurs_.automatico ? 0 : 1, "FINESTRELLE"};
            e[6] = {"AUTO", rakurs_.automatico ? 2 : 1, ""};
            e[7] = {"TV", 1, ""};
            break;
        }
        case REG:
            e[0] = {"REG", nastro_acceso_ ? 2 : 1, ""};
            e[1] = {"SEGN", nastro_acceso_ ? 1 : 0, "SEGNA"};
            e[2] = {"RIAV", 0, "RIAVVOLGI"};
            if (regole_.fkp_105) e[3] = {"ФКП", fkp_.automatico ? 2 : 1, "AUTOMATICO"};   // 1.1.0
            break;
        default:   // TV
            e[0] = {canale_ == Canale::ir ? "IR" : canale_ == Canale::bl ? "BL" : "TV", 2, "CANALE"};
            e[1] = canale_ir() ? EtichettaMfd{ir_nero_caldo_ ? "NC" : "BC", 1, "POLARITÀ"} : EtichettaMfd{ZOOM[torretta_.campo()], 1, ""};
            e[2] = {"SERV", 1, "ASSERV"};
            e[3] = {"LAS", laser_ ? 2 : 1, "LASER"};
            e[4] = {"ARMI", 1, ""};
            e[5] = {"REG", 1, ""};
            e[6] = {"BER", bersaglio_scelto_ >= 0 ? 2 : 1, "BERSAGLI"};
            e[7] = {"INS", punto_ ? 2 : 1, "INSEGUIMENTO"};
            e[8] = {"STAT", sistemi_.attenzione(aereo_) || avionica_.attenzione() || avionica_.grave() ? 2 : 1, "STATO"};
            break;
    }
    e[9] = {"PAG", 1, ""};
    return e;
}

// --- le pagine, sulla griglia 128×90 ---

void VoloProva::pagina_arma() {
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        conta_fuori_pagina(x, y, s, al);
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    if (!kab_) {
        scrivi(64, 40, "NESSUNA ARMA", 6, Allinea::centro);
        return;
    }
    if (regole_.carico_075 && baie_dati_) {
        // dalla 0.75 il carico vero: le principali accese se hanno qualcosa, il serbatoio come SB; sotto le laterali e il carburante di baia
        scrivi(4, 3, kab_rimaste_ > 0 ? "KAB-500L X" + std::to_string(kab_rimaste_) : "KAB-500L: NO", 7);
        for (int i = 0; i < 2; ++i) {
            const CaricoBaia& b = carico_montato_.baie[static_cast<std::size_t>(i)];
            scrivi(100 + 24 * i, 3, b.serbatoio ? "SB" : baie_.baie[static_cast<std::size_t>(i)].nome, b.serbatoio || vive_[static_cast<std::size_t>(i)] > 0 ? 7 : 2, Allinea::destra);
        }
        std::string sotto;
        for (int i = 2; i < 4; ++i) {
            const CaricoBaia& b = carico_montato_.baie[static_cast<std::size_t>(i)];
            const Armeria::Voce* v = b.arma.empty() ? nullptr : armeria_.trova(b.arma);
            sotto += baie_.baie[static_cast<std::size_t>(i)].nome + (v && vive_[static_cast<std::size_t>(i)] > 0 ? " " + v->d.nome : " -") + " ";
        }
        double sb = 0.0;
        for (const double k : serbatoi_baia_) sb += k;
        if (carico_montato_.baie[0].serbatoio || carico_montato_.baie[1].serbatoio) sotto += "SB " + numero(sb, 0);
        scrivi(4, 83, sotto, 5);   // 0.76: a 84 la riga usciva di un pixel sotto il bordo della pagina, tagliata (difetto della 0.75.0)
    } else {
        scrivi(4, 3, "KAB-500L", 7);
        // la prima parte dalla baia 1
        scrivi(100, 3, "B1", kab_rimaste_ >= 2 ? 7 : 2, Allinea::destra);
        scrivi(124, 3, "B2", kab_rimaste_ >= 1 ? 7 : 2, Allinea::destra);
    }
    const auto& s = aereo_.stato();
    // la zona di lancio: la tabella della finestra, una stima in volo diritto e livellato, sulla rotta; decide «SGANCIO» nell'HUD, che simula lo sgancio di adesso.
    // Col laser in raffreddamento, solo la caduta libera. E la distanza dal bersaglio designato
    scrivi(4, 15, "ZONA DI LANCIO", 5);
    std::optional<double> distanza;
    if (punto_ && torretta_fuori()) distanza = std::hypot((*punto_)[0] - s.x, (*punto_)[1] - s.y) / 1000.0;
    if (distanza) scrivi(124, 15, numero(*distanza, 1), 7, Allinea::destra);
    t.cornice(4, 25, 120, 10, static_cast<std::uint8_t>(C + 5));
    if (impatto_ && kab_rimaste_ > 0) {
        const double portata = std::hypot((*impatto_)[0] - s.x, (*impatto_)[1] - s.y) / 1000.0;
        const DatiArma::Finestra& f = kab_->finestra;
        const auto vel = aereo_.verso_mondo({s.u, s.v, s.w});
        const DatiArma::Finestra::Limiti l = f.limiti(caduta_s_, std::hypot(vel[0], vel[1]));
        const double lungo = raffredda_ ? f.balistico : l.lungo, corto = raffredda_ ? -f.balistico : l.corto;
        const double dmin = std::max(portata - lungo / 1000.0, 0.0), dmax = portata - corto / 1000.0;
        const double fondo = std::max({8.0, dmax * 1.25, distanza.value_or(0.0) * 1.1});
        const double k = 120.0 / fondo;
        const int x0 = 4 + static_cast<int>(dmin * k), x1 = 4 + static_cast<int>(dmax * k);
        t.rettangolo_pieno(x0, 26, std::max(x1 - x0, 1), 8, static_cast<std::uint8_t>(C + 3));
        if (distanza) {
            const int x = std::min(4 + static_cast<int>(*distanza * k), 123);
            t.linea_verticale(x, 23, 36, static_cast<std::uint8_t>(C + 7));
        }
        scrivi(4, 37, numero(dmin, 1) + " - " + numero(dmax, 1) + " KM", 5);
    } else {
        scrivi(4, 37, "NESSUNA SOLUZIONE", 3);
    }
    const double sul_terreno = s.z - terreno_.quota(s.x, s.y);
    const bool quota_ok = sul_terreno >= kab_->quota_min && sul_terreno <= kab_->quota_max;
    scrivi(4, 49, "QUOTA " + numero(sul_terreno, 0) + " M", 6);
    scrivi(124, 49, quota_ok ? "OK" : "NO", quota_ok ? 6 : 7, Allinea::destra);
    scrivi(4, 58, "V " + numero(aereo_.velocita_indicata() * 3.6, 0) + " KM/H", 6);
    scrivi(4, 67, std::string("LASER ") + (laser_auto_ ? "DA T-12" : "A MANO"), 6);
    if (t_impatto_) scrivi(4, 76, "IMPATTO T-" + numero(*t_impatto_, 0), 7);
    else if (impatto_ && kab_rimaste_ > 0) scrivi(4, 76, "CADUTA " + numero(caduta_s_, 0) + " S", 6);
}

void VoloProva::pagina_laser() {
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    // i codici non si cambiano ancora: laser e bombe hanno lo stesso, e i tasti COD sono spenti
    scrivi(4, 3, "CODICE K2", 6);
    scrivi(4, 12, std::string("B1 KAB ") + (kab_rimaste_ >= 2 ? "K2  OK" : "VUOTA"), kab_rimaste_ >= 2 ? 6 : 3);
    scrivi(4, 21, std::string("B2 KAB ") + (kab_rimaste_ >= 1 ? "K2  OK" : "VUOTA"), kab_rimaste_ >= 1 ? 6 : 3);
    const std::string stato = raffredda_ ? "RAFFR " + numero(calore_s_ * LASER_RAFFREDDA_S / LASER_MAX_S, 0) + " S"
                              : laser_   ? "ACCESO"
                              : torretta_fuori() ? "PRONTO" : "TORRETTA DENTRO";
    scrivi(4, 32, stato, raffredda_ || laser_ ? 7 : 5);
    // il ciclo: pieno = pronto, si svuota designando (tavola C1)
    scrivi(4, 43, "CICLO", 5);
    t.cornice(40, 42, 84, 8, static_cast<std::uint8_t>(C + 5));
    const int pieno = static_cast<int>(std::lround((1.0 - calore_s_ / LASER_MAX_S) * 82.0));
    if (pieno > 0) t.rettangolo_pieno(41, 43, pieno, 6, static_cast<std::uint8_t>(C + 6));
    // il tempo di designazione che serve contro quello che resta
    const double disp = raffredda_ ? 0.0 : LASER_MAX_S - calore_s_;
    const double serve = t_impatto_ ? *t_impatto_ : caduta_s_;
    const bool soluzione = t_impatto_ || (impatto_ && kab_rimaste_ > 0);
    scrivi(4, 54, "SERVE " + (soluzione ? numero(serve, 0) : std::string("--")) + " DISP " + numero(disp, 0) + " S",
           soluzione && serve > disp ? 7 : 6);
    scrivi(4, 66, std::string("AUTO ") + (laser_auto_ ? "T-12 INSERITO" : "DISINSERITO"), laser_auto_ ? 7 : 5);
    {
        const int b = static_cast<int>(ir_bombola_s_), u = static_cast<int>(ir_uso_s_);
        const std::string av = avviso_termico();
        scrivi(4, 78, "IR " + (av.empty() ? std::string("PRONTO") : av) + "  GAS " + std::to_string(b / 60) + "  USO " + std::to_string(u / 60) + ":" + (u % 60 < 10 ? "0" : "") + std::to_string(u % 60), av == "GUASTO" || av == "CALDO" || av == "RISERVA" ? 7 : ir_acceso_ ? 6 : 4);
    }
}

void VoloProva::pagina_reg() {
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g)); };
    t.riempi(static_cast<std::uint8_t>(C));
    scrivi(4, 3, "NASTRO " + minuti_secondi(nastro_s_) + "/" + minuti_secondi(NASTRO_MAX_S), nastro_acceso_ ? 7 : 4);
    t.cornice(4, 14, 120, 8, static_cast<std::uint8_t>(C + 5));
    const int pieno = static_cast<int>(nastro_s_ / NASTRO_MAX_S * 118.0);
    if (pieno > 0) t.rettangolo_pieno(5, 15, pieno, 6, static_cast<std::uint8_t>(C + 6));
    for (const auto& s : segni_) {
        const int x = 4 + static_cast<int>(s.nastro / NASTRO_MAX_S * 119.0);
        t.linea_verticale(x, 23, 27, static_cast<std::uint8_t>(C + 7));
    }
    // 1.1.0 (regola fkp_105): gli scatti del ФКП sono segni sul nastro anche loro, sopra la striscia; la riga in fondo, la pellicola e il modo
    const bool fkp = regole_.fkp_105;
    if (fkp)
        for (const auto& f : fkp_.fotogrammi)
            if (f.nastro_s >= 0.0) t.linea_verticale(4 + static_cast<int>(f.nastro_s / NASTRO_MAX_S * 119.0), 11, 13, static_cast<std::uint8_t>(C + 6));
    if (fkp) {
        const std::string modo = fkp_.rimasti <= 0 ? "FINITA" : fkp_.automatico ? "AUT" : "MANO";
        scrivi(4, 81, "ФКП " + std::to_string(fkp_.rimasti) + "/" + std::to_string(dati_fkp().fotogrammi) + " " + modo, fkp_.rimasti <= 0 ? 7 : 6);
    }
    // gli ultimi segni, coi più recenti in fondo
    const std::size_t quanti = fkp ? 5 : 6;
    const std::size_t da = segni_.size() > quanti ? segni_.size() - quanti : 0;
    for (std::size_t i = da; i < segni_.size(); ++i)
        scrivi(4, 31 + static_cast<int>(i - da) * 10, orologio(segni_[i].t) + " " + segni_[i].testo, 6);
    if (segni_.empty()) scrivi(4, 31, nastro_acceso_ ? "NESSUN SEGNO" : "FERMO", 4);
}

void VoloProva::pagina_radio() {
    // Le radio si sintonizzano, e sotto c'è la lista dei fari, come sulla scheda del pilota. Non chiedono niente all'inerziale: si possono confrontare con la carta
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    constexpr int CARATTERE = 6;
    const auto sottolinea = [&](int x, int y, int quanti) { t.linea_orizzontale(x, x + quanti * CARATTERE - 2, y + 8, static_cast<std::uint8_t>(C + 7)); };
    static const char* FONTI[N_FONTI] = {"A VISTA", "RSBN", "ARK"};
    scrivi(4, 3, std::string("FIX ") + FONTI[fonte_fix_], 6);
    if (radio_campo_ == 0) sottolinea(4 + 4 * CARATTERE, 3, static_cast<int>(std::string(FONTI[fonte_fix_]).size()));
    if (avionica_.nav_persa()) scrivi(124, 3, "NAV PERSA", 7, Allinea::destra);
    else if (avionica_.nav_a_stima()) scrivi(124, 3, "A STIMA", 7, Allinea::destra);
    else if (ark_primo_) scrivi(124, 3, "1 RIL", 7, Allinea::destra);
    // l'ARK: la frequenza, e l'ago sul faro che risponde. L'identificativo si sente in Morse: qui si legge
    char khz[8];
    std::snprintf(khz, sizeof khz, "%4d", ark_khz_);
    scrivi(4, 13, std::string("ARK") + khz, avionica_.funziona(Avionica::ark) ? 6 : 3);
    if (radio_campo_ >= 1 && radio_campo_ <= 3) sottolinea(4 + (3 + radio_campo_) * CARATTERE, 13, 1);
    const int fa = faro_ark();
    if (const auto r = ark_rilevamento(fa)) {
        // chi suona: il Morse in cuffia, e qui una spia che lo segue. Una radio non ha identificativo: si sente il programma
        const std::string& id = fari_[static_cast<std::size_t>(fa)].id;
        scrivi(58, 13, id.empty() ? std::string("RAD") : id, 7);
        if (tono_morse()) t.rettangolo_pieno(82, 14, 5, 5, static_cast<std::uint8_t>(C + 7));
        scrivi(124, 13, numero(std::fmod(*r + 180.0, 360.0), 0), 6, Allinea::destra);
    } else {
        scrivi(124, 13, avionica_.funziona(Avionica::ark) ? "NIENTE" : "MUTO", 3, Allinea::destra);
    }
    // l'RSBN: il canale, e azimut e distanza se il faro è in vista
    const auto& st = aereo_.stato();
    scrivi(4, 23, "RSBN " + std::to_string(rsbn_canale_), avionica_.funziona(Avionica::rsbn) ? 6 : 3);
    if (radio_campo_ == 4) sottolinea(4 + 5 * CARATTERE, 23, rsbn_canale_ >= 10 ? 2 : 1);
    const int fr = faro_rsbn();
    if (rsbn_riceve(fr)) {
        const Faro& f = fari_[static_cast<std::size_t>(fr)];
        scrivi(124, 23, numero(std::fmod(std::atan2(f.x - st.x, f.y - st.y) / G + 360.0, 360.0), 0) + " " + numero(std::hypot(f.x - st.x, f.y - st.y) / 1000.0, 0) + "KM", 6, Allinea::destra);
    } else {
        scrivi(124, 23, !avionica_.funziona(Avionica::rsbn) ? "MUTO" : fr < 0 ? "NIENTE" : "NO VISTA", 3, Allinea::destra);
    }
    // la VHF: il canale, e di chi è
    {
        const bool viva = radio_accesa();
        scrivi(4, 33, "VHF " + std::to_string(radio_preimpostato() + 1), viva ? 6 : 3);
        if (radio_campo_ == 6) sottolinea(4 + 4 * CARATTERE, 33, radio_preimpostato() >= 9 ? 2 : 1);
        scrivi(124, 33, radio_riga().substr(8), viva ? 6 : 3, Allinea::destra);
    }
    // il goniometro: il modo, e da dove viene quel che si sente
    {
        static constexpr const char* MODI[3] = {"OFF", "RIL", "COR"};
        const RilevamentoRadio g = rilevamento_radio();
        scrivi(4, 43, std::string("GON ") + MODI[gon_modo_], gon_modo_ > 0 ? 6 : 3);
        if (radio_campo_ == 7) sottolinea(4 + 4 * CARATTERE, 43, 3);
        if (g.attivo) {
            char b[8];
            std::snprintf(b, sizeof b, "%03d", static_cast<int>(std::lround(g.gradi)) % 360);
            scrivi(124, 43, b, 7, Allinea::destra);
        }
    }
    t.linea_orizzontale(4, 123, 53, static_cast<std::uint8_t>(C + 3));
    // con il cursore sulla VHF, la scheda delle frequenze: quattro attorno a quella scelta
    if (radio_campo_ == 6 && etere_) {
        const int n = etere_->preimpostati(), scelto = radio_preimpostato();
        int y = 56;
        for (int i = std::clamp(scelto - 1, 0, std::max(n - 4, 0)), fine = std::min(i + 4, n); i < fine; ++i) {
            const CanaleRadio& c = etere_->canali()[static_cast<std::size_t>(i)];
            const int g = i == scelto ? 7 : 5;
            scrivi(4, y, c.stazione.substr(0, 14), g);
            scrivi(124, y, c.frequenza(), g, Allinea::destra);
            y += 8;
        }
        return;
    }
    // la scheda: i radiofari nostri; col cursore sul canale, gli RSBN; sull'ultimo campo, quelli degli altri
    // sono tanti: i quattro più vicini
    std::vector<int> scheda;
    for (int i = 0; i < static_cast<int>(fari_.size()); ++i) {
        const Faro& f = fari_[static_cast<std::size_t>(i)];
        if (f.in_lista && (radio_campo_ == 4 ? f.rsbn != 0 : f.khz != 0 && f.nemico == (radio_campo_ == 5))) scheda.push_back(i);
    }
    const auto lontano = [&](int i) { return std::hypot(fari_[static_cast<std::size_t>(i)].x - st.x, fari_[static_cast<std::size_t>(i)].y - st.y); };
    std::stable_sort(scheda.begin(), scheda.end(), [&](int a, int b) { return lontano(a) < lontano(b); });
    if (scheda.size() > 4) scheda.resize(4);
    int y = 56;
    for (const int i : scheda) {
        const Faro& f = fari_[static_cast<std::size_t>(i)];
        const bool scelto = radio_campo_ == 4 ? f.rsbn == rsbn_canale_ : f.khz == ark_khz_;
        const bool vivo = faro_vivo(i);
        scrivi(4, y, f.nome.substr(0, 11), !vivo ? 2 : scelto ? 7 : 5);
        scrivi(124, y, !vivo ? "TACE" : radio_campo_ == 4 ? "CH " + std::to_string(f.rsbn) : std::to_string(f.khz) + " " + (f.id.empty() ? "RAD" : f.id), !vivo ? 2 : scelto ? 7 : 5, Allinea::destra);
        y += 8;
    }
}

void VoloProva::pagina_nav(const Posa& a) {
    if (nav_radio_) {
        pagina_radio();
        return;
    }
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    if (rotta_.empty()) {
        scrivi(64, 40, "NESSUNA ROTTA", 6, Allinea::centro);
        return;
    }
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double v_suolo = std::hypot(v[0], v[1]);
    scrivi(4, 3, "PRUA " + numero(std::fmod(a.prua + 360.0, 360.0), 0), 6);
    scrivi(124, 3, "VS " + numero(v_suolo * 3.6, 0), 6, Allinea::destra);
    const auto guida = punto_guida();   // in RIT la base
    if (!guida) {
        scrivi(64, 40, "ROTTA FINITA", 6, Allinea::centro);
        return;
    }
    const Punto& p = *guida;
    // dove l'inerziale crede di essere
    const double ax = a.x + avionica_.errore_nav_x(), ay = a.y + avionica_.errore_nav_y();
    const double dist = std::hypot(p.x - ax, p.y - ay);
    const double ril = std::fmod(std::atan2(p.x - ax, p.y - ay) / G + 360.0, 360.0);
    // il vento, come lo calcola il navigatore col Doppler: da dove viene e quanto. Senza Doppler non lo sa
    if (avionica_.funziona(Avionica::doppler)) {
        const auto w = aereo_.vento();
        const double v = std::hypot(w[0], w[1]);
        scrivi(124, 75, "VENTO " + numero(std::fmod(std::atan2(-w[0], -w[1]) / G + 360.0, 360.0), 0) + "/" + numero(v, 0), 5, Allinea::destra);
    }
    scrivi(4, 15, "PUNTO " + p.nome, 7);
    scrivi(124, 15, std::to_string(prossimo_ + 1) + "/" + std::to_string(rotta_.size()), 5, Allinea::destra);
    scrivi(4, 27, "RIL  " + numero(ril, 0), 6);
    scrivi(124, 27, numero(dist / 1000.0, 1) + " KM", 6, Allinea::destra);
    // l'arrivo stimato alla velocità al suolo di adesso, contro il tempo previsto
    const double arrivo = arrivo_stimato(p);
    scrivi(4, 39, "TRA  " + (arrivo >= 0.0 ? minuti_secondi(arrivo - tempo()) : std::string("--:--")), 6);
    if (arrivo >= 0.0) scrivi(4, 51, "STIMA " + orologio(arrivo), 6);
    if (p.tempo_s >= 0.0) {
        scrivi(4, 63, "PREV  " + orologio(p.tempo_s), 6);
        if (arrivo >= 0.0) {
            // il fosforo non ha il meno tipografico di numero()
            const double scarto = arrivo - p.tempo_s;
            scrivi(4, 75, std::string("SCARTO ") + (scarto < 0.0 ? "-" : "+") + numero(std::abs(scarto), 0) + " S", std::abs(scarto) > 30.0 ? 7 : 6);
        }
    }
}

void VoloProva::pagina_elenco() {
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g)); };
    t.riempi(static_cast<std::uint8_t>(C));
    if (rotta_.empty()) {
        scrivi(4, 40, "NESSUN PIANO", 6);
        return;
    }
    scrivi(4, 3, "PT", 4);
    scrivi(28, 3, "PREVISTO", 4);
    scrivi(80, 3, "PASSATO", 4);
    t.linea_orizzontale(4, 123, 11, static_cast<std::uint8_t>(C + 3));
    // sette righe, che comprendano il prossimo punto
    const int n = static_cast<int>(rotta_.size()), da = std::clamp(prossimo_ - 3, 0, std::max(n - 7, 0));
    for (int i = da; i < std::min(da + 7, n); ++i) {
        const auto k = static_cast<std::size_t>(i);
        const int y = 15 + (i - da) * 10;
        const int g = i == prossimo_ ? 7 : i < prossimo_ ? 4 : 6;
        scrivi(4, y, (i == prossimo_ ? ">" : " ") + rotta_[k].nome, g);
        scrivi(28, y, rotta_[k].tempo_s >= 0.0 ? orologio(rotta_[k].tempo_s) : "--", g);
        if (k < passati_.size() && passati_[k] >= 0.0) scrivi(80, y, orologio(passati_[k]), g);
    }
}

void VoloProva::pagina_piano() {
    if (piano_elenco_) {
        pagina_elenco();
        return;
    }
    // la carta del tragitto: la rotta con i suoi punti, il prossimo pieno, quello scelto cerchiato, la partenza, l'aereo, i radar
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    const auto colore = [C](int g) { return static_cast<std::uint8_t>(C + g); };
    t.riempi(colore(0));
    if (rotta_.empty()) {
        fosforo_.disegna(t, 64, 30, "NESSUN PIANO", colore(6), Allinea::centro);
        return;
    }
    double cx, cy, scala;
    griglia_piano(cx, cy, scala);
    const auto griglia = [&](double x, double y, int& gx, int& gy) {
        gx = static_cast<int>(std::lround(PIANO_W / 2.0 + (x - cx) / scala));
        gy = static_cast<int>(std::lround(PIANO_H / 2.0 - (y - cy) / scala));
    };
    // sotto tutto, la carta del teatro in fosforo tenue: boschi a retino, acqua, abitati, curve ogni 200 m. Si rifà solo se la scala cambia
    if (sfondo_piano_.empty() || sfondo_piano_chiave_[0] != cx || sfondo_piano_chiave_[1] != cy || sfondo_piano_chiave_[2] != scala) {
        sfondo_piano_.resize(static_cast<std::size_t>(PIANO_W) * PIANO_H);
        sfondo_piano_chiave_[0] = cx, sfondo_piano_chiave_[1] = cy, sfondo_piano_chiave_[2] = scala;
        const double x0 = terreno_.x(0) - terreno_.lato() / 2, y0 = terreno_.y(0) + terreno_.lato() / 2;
        const auto mondo_x = [&](int gx) { return cx + (gx - PIANO_W / 2.0) * scala; };
        const auto mondo_y = [&](int gy) { return cy - (gy - PIANO_H / 2.0) * scala; };
        for (int gy = 0; gy < PIANO_H; ++gy)
            for (int gx = 0; gx < PIANO_W; ++gx) {
                const double x = mondo_x(gx), y = mondo_y(gy);
                const int col = static_cast<int>((x - x0) / terreno_.lato()), rig = static_cast<int>((y0 - y) / terreno_.lato());
                std::uint8_t c = colore(0);
                if (col >= 0 && rig >= 0 && col < terreno_.colonne() && rig < terreno_.righe()) {
                    switch (terreno_.suolo_cella(col, rig)) {
                        case Suolo::latifoglie: case Suolo::conifere: c = (gx + gy) % 2 == 0 ? colore(1) : colore(0); break;
                        case Suolo::acqua: c = colore(2); break;
                        case Suolo::abitato: case Suolo::industria: c = colore(2); break;
                        default: break;
                    }
                    const int q = static_cast<int>(terreno_.quota(x, y) / 200.0);
                    if (q != static_cast<int>(terreno_.quota(mondo_x(gx + 1), y) / 200.0) || q != static_cast<int>(terreno_.quota(x, mondo_y(gy + 1)) / 200.0))
                        c = colore(1);
                }
                sfondo_piano_[static_cast<std::size_t>(gy) * PIANO_W + gx] = c;
            }
    }
    for (int gy = 0; gy < PIANO_H; ++gy) std::copy_n(sfondo_piano_.begin() + static_cast<std::ptrdiff_t>(gy) * PIANO_W, PIANO_W, t.riga(gy));
    t.imposta_ritaglio({0, 0, PIANO_W, PIANO_H});
    int qx, qy, px, py;
    // i radar accesi, con la portata a Pd 0,5 verso l'aspetto di adesso, senza terreno, come sulla pagina CART
    if (difesa_) {
        const BersaglioRadar b = bersaglio();
        for (const auto& rd : difesa_->radar())
            if (rd->acceso()) {
                griglia(rd->x(), rd->y(), px, py);
                t.rettangolo_pieno(px, py, 2, 2, colore(4));
                const Passaggio st = rd->stima(b, firma_, terreno_);
                const double r50 = std::pow(rd->dati().k_r() * st.sigma / snr_richiesto_sw1(0.5, rd->dati().pfa), 0.25) / scala;
                for (int k = 0; k < 48; k += 2) {
                    const double a0 = 2.0 * std::numbers::pi * k / 48, a1 = 2.0 * std::numbers::pi * (k + 1) / 48;
                    t.linea(px + static_cast<int>(r50 * std::sin(a0)), py - static_cast<int>(r50 * std::cos(a0)), px + static_cast<int>(r50 * std::sin(a1)),
                            py - static_cast<int>(r50 * std::cos(a1)), colore(3));
                }
            }
    }
    griglia(partenza_xy_[0], partenza_xy_[1], qx, qy);
    for (std::size_t i = 0; i < rotta_.size(); ++i) {
        griglia(rotta_[i].x, rotta_[i].y, px, py);
        t.linea(qx, qy, px, py, colore(static_cast<int>(i) < prossimo_ ? 3 : 5));
        qx = px, qy = py;
    }
    // 0.88.1 (D68): le sigle non si coprono fra loro (posto_sigla, luoghi.hpp): a destra come prima, poi sopra, sotto, a sinistra
    NomiSullaCarta sigle;
    for (std::size_t i = 0; i < rotta_.size(); ++i) {
        griglia(rotta_[i].x, rotta_[i].y, px, py);
        sigle.libero(px - 2, py - 2, 5, 5);
    }
    for (std::size_t i = 0; i < rotta_.size(); ++i) {
        griglia(rotta_[i].x, rotta_[i].y, px, py);
        const int k = static_cast<int>(i);
        const int g = k == selezionato_ ? 7 : k < prossimo_ ? 3 : 6;
        if (k == prossimo_) t.rettangolo_pieno(px - 1, py - 1, 3, 3, colore(g));
        else t.cornice(px - 1, py - 1, 3, 3, colore(g));
        if (k == selezionato_) t.cornice(px - 3, py - 3, 7, 7, colore(7));
        const int w = fosforo_.misura(rotta_[i].nome) + 1;
        auto q = posto_sigla(sigle, px, py, w, 7, std::array<std::array<int, 2>, 5>{{{4, -3}, {-w / 2, -11}, {-w / 2, 4}, {-4 - w, -3}, {4, -11}}});
        if (q[0] == px + 4 && q[1] == py - 3) q[0] = std::min(px + 4, PIANO_W - 12);   // a destra, dentro la pagina come prima
        fosforo_.disegna(t, q[0], q[1], rotta_[i].nome, colore(g));
    }
    disegna_tracciato_sau(t, griglia, colore(5));
    disegna_annotazioni(t, griglia, colore(6));
    griglia(posa_.x, posa_.y, px, py);
    const double pr = posa_.prua * G;
    t.linea(px, py, px + static_cast<int>(std::lround(std::sin(pr) * 5)), py - static_cast<int>(std::lround(std::cos(pr) * 5)), colore(7));
    t.rettangolo_pieno(px - 1, py - 1, 2, 2, colore(7));
    // la scala: una tacca tonda, in un angolo
    const double km = scala * 40.0 / 1000.0;
    const double tonda = km >= 20.0 ? 20.0 : km >= 10.0 ? 10.0 : km >= 5.0 ? 5.0 : km >= 2.0 ? 2.0 : km >= 1.0 ? 1.0 : 0.5;
    const int barra = static_cast<int>(tonda * 1000.0 / scala);
    t.rettangolo_pieno(1, 1, barra + 4, 9, colore(0));
    t.linea_orizzontale(3, 3 + barra, 8, colore(7));
    fosforo_.disegna(t, 3, 0, numero(tonda, tonda < 1.0 ? 1 : 0) + " KM", colore(7));
    t.togli_ritaglio();
    // sotto, il punto scelto, o che cosa si può fare
    t.linea_orizzontale(0, 127, PIANO_H, colore(3));
    if (selezionato_ >= 0 && selezionato_ < static_cast<int>(rotta_.size())) {
        const Punto& p = rotta_[static_cast<std::size_t>(selezionato_)];
        fosforo_.disegna(t, 3, PIANO_H + 3, p.nome + " " + numero(std::hypot(p.x - posa_.x, p.y - posa_.y) / 1000.0, 1) + " KM", colore(7));
        fosforo_.disegna(t, 125, PIANO_H + 3, p.tempo_s >= 0.0 ? orologio(p.tempo_s) : std::string("--"), colore(6), Allinea::destra);
        fosforo_.disegna(t, 3, PIANO_H + 13, punto_modificabile(selezionato_) ? "CLIC: LO SPOSTA" : "FISSO", colore(5));
    } else {
        fosforo_.disegna(t, 3, PIANO_H + 3, "CLIC SU PUNTO: SCEGLI", colore(5));
        fosforo_.disegna(t, 3, PIANO_H + 13, "ALTROVE: PUNTO NUOVO", colore(5));
    }
}

void VoloProva::pagina_conf() {
    // flap per lato, in gradi e con la barra; aerofreno; le tre gambe. Tutto com'è davvero, non come dice la leva
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    const auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al); };
    t.riempi(static_cast<std::uint8_t>(C));
    if (conf_struttura_) {
        // le zone: quanto carico adesso, e a che stadio. La fatica in fondo
        static constexpr const char* NOMI_Z[N_ZONE_STRUTTURA] = {"ALA S INT", "ALA D INT", "ALA S EST", "ALA D EST", "DER S", "DER D", "FUSOL.", "CODA"};
        static constexpr const char* STADI[5] = {"SANA", "DEFORM.", "CRICCA", "VIA PERSA", "VIA"};
        for (int i = 0; i < N_ZONE_STRUTTURA; ++i) {
            const auto z = static_cast<ZonaStruttura>(i);
            const int y = 2 + i * 9;
            const bool male = struttura_.stadio(z) != Stadio::sana;
            scrivi(4, y, NOMI_Z[i], male ? 7 : 5);
            const double l = std::clamp(struttura_.carico(z), 0.0, 1.5);
            t.cornice(62, y, 24, 7, static_cast<std::uint8_t>(C + 4));
            t.rettangolo_pieno(63, y + 1, static_cast<int>(22.0 * l / 1.5), 5, static_cast<std::uint8_t>(C + (l > 1.0 ? 7 : 5)));
            scrivi(124, y, STADI[static_cast<int>(struttura_.stadio(z))], male ? 7 : 5, Allinea::destra);
        }
        char b[32];
        std::snprintf(b, sizeof b, "FATICA %.1f%%", struttura_.fatica() * 100.0);
        scrivi(4, 79, b, 6);
        return;
    }
    static constexpr const char* NOMI_FLAP[4] = {"SU", "10", "20", "30"};
    scrivi(4, 3, std::string("FLAP LEVA ") + NOMI_FLAP[std::clamp(flap_tacca_, 0, 3)], 7);
    for (int i = 0; i < 2; ++i) {
        const int y = 13 + i * 10;
        scrivi(4, y, i == 0 ? "SX" : "DX", 6);
        t.cornice(20, y, 72, 7, static_cast<std::uint8_t>(C + 4));
        t.rettangolo_pieno(21, y + 1, static_cast<int>(70.0 * conf_.flap(i) / 30.0), 5, static_cast<std::uint8_t>(C + 7));
        scrivi(124, y, conf_.flap_strappato(i) ? "VIA" : conf_.flap_bloccato(i) ? "BLOC" : numero(conf_.flap(i), 0), conf_.flap_bloccato(i) || conf_.flap_strappato(i) ? 7 : 6, Allinea::destra);
    }
    scrivi(4, 35, "AEROFRENO", 6);
    scrivi(124, 35, conf_.aerofreno_strappato() ? "VIA" : conf_.aerofreno_bloccato() ? "BLOC" : conf_.aerofreno() > 0.5 ? numero(conf_.aerofreno(), 0) : "CHIUSO", conf_.aerofreno() > 0.5 ? 7 : 5, Allinea::destra);
    scrivi(4, 47, std::string("CARRELLO LEVA ") + (carrello_giu_ ? "GIU" : "SU"), 7);
    static constexpr const char* NOMI_G[3] = {"ANT", "SX", "DX"};
    for (int i = 0; i < 3; ++i) {
        const int y = 57 + i * 9;
        scrivi(4, y, NOMI_G[i], 6);
        const StatoGamba g = conf_.stato_gamba(i);
        const char* cosa = g == StatoGamba::su ? "SU" : g == StatoGamba::giu ? "GIU BLOC." : g == StatoGamba::incastrata ? "INCASTRATA" : g == StatoGamba::pendente ? "PENDENTE" : g == StatoGamba::strappata ? "STRAPPATA" : "IN MOTO";
        scrivi(124, y, cosa, g == StatoGamba::su || g == StatoGamba::giu ? 6 : 7, Allinea::destra);
    }
}

void VoloProva::pagina_stato(const Posa&) {
    // lo stato del mezzo, una riga per sistema: i motori con giri e stato, l'idraulica, il carburante, firma, torretta, baie; brillante se c'è da fare
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    int y = 3;
    for (int i = 0; i < 2; ++i, y += 10) {
        const auto& m = sistemi_.motore(i);
        std::string st = "OK";
        int g = 5;
        if (m.fuoco) st = "FUOCO " + numero(m.fuoco_s, 0), g = 7;
        else if (aereo_.motore_grippato(i)) st = "GRIPPATO", g = 7;
        else if (m.riaccensione_s >= 0.0) st = "ACCENS " + numero(m.riaccensione_s, 0), g = 7;
        else if (!aereo_.motore_acceso(i)) st = m.bruciato ? "BRUCIATO" : "SPENTO", g = 7;
        else if (m.bruciato) st = "BRUCIATO", g = 7;
        else if (m.danneggiato) st = "DANNO", g = 7;
        scrivi(3, y, "MOT" + std::to_string(i + 1) + " " + numero(aereo_.giri(i) * 100.0, 0) + "%", 6);
        scrivi(125, y, st, g, Allinea::destra);
    }
    for (int i = 0; i < 2; ++i, y += 10) {
        const double bar = sistemi_.idraulica_bar(i, aereo_), liv = sistemi_.livello_idraulica(i);
        scrivi(3, y, "IDR" + std::to_string(i + 1) + " " + numero(bar, 0), 6);
        scrivi(125, y, bar <= 0.0 ? "A SECCO" : liv < 1.0 ? "PERDE " + numero(liv * 100.0, 0) + "%" : "OK", bar <= 0.0 || liv < 1.0 ? 7 : 5, Allinea::destra);
    }
    const double perdita = sistemi_.perdita_kg_s();
    scrivi(3, y, "CARB " + numero(aereo_.carburante(), 0), 6);
    scrivi(125, y, perdita > 0.0 ? "-" + numero(perdita, 1) + " KG/S" : "OK", perdita > 0.0 ? 7 : 5, Allinea::destra);
    y += 10;
    scrivi(3, y, "FIRMA", 6);
    scrivi(125, y, sistemi_.moltiplica_sigma() > 1.0 ? "×" + numero(sistemi_.moltiplica_sigma(), 0) : "OK", sistemi_.moltiplica_sigma() > 1.0 ? 7 : 5, Allinea::destra);
    y += 10;
    scrivi(3, y, "TORR", 6);
    scrivi(50, y, sistemi_.torretta_guasta() ? "GUASTA" : "OK", sistemi_.torretta_guasta() ? 7 : 5);
    scrivi(125, y, sistemi_.baia_bloccata() ? "BAIA APERTA" : "BAIE OK", sistemi_.baia_bloccata() ? 7 : 5, Allinea::destra);
    y += 10;
    scrivi(3, y, "COLPI " + std::to_string(sistemi_.colpi()), 5);
    const auto& mo0 = sistemi_.motore(0);
    const auto& mo1 = sistemi_.motore(1);
    scrivi(125, y, std::string("EST ") + (mo0.estintore ? "1" : "-") + (mo1.estintore ? "2" : "-"), 5, Allinea::destra);
}

namespace {
enum ZonaSagoma : std::uint8_t { FUORI, PELLE, SERBATOI, MOTORE1, MOTORE2, IDRAULICA1, IDRAULICA2, BAIE, TORRETTA, N_ZONE };
}

void VoloProva::prepara_sagoma() {
    // La sagoma dal modello, vista dall'alto col muso in su: ogni faccia riempie la sua zona. Motori, baie, torretta e superfici vengono dalle parti e dai materiali del
    // modello; i serbatoi non ci sono, quindi sono una PROPOSTA di disegno: la parte interna delle ali attorno alle baie, come dossier 09 §5 li mette (ali e fusoliera).
    // Le superfici di comando sinistre sono dell'impianto idraulico 1, le destre del 2: PROPOSTA anche questa
    sagoma_.assign(static_cast<std::size_t>(SAGOMA_W) * SAGOMA_H, FUORI);
    if (!mod_prizrak_) return;
    const Modello& m = *mod_prizrak_;
    double xmin = 1e9, xmax = -1e9, ymax = 0.0;
    for (std::size_t i = 0; i + 2 < m.vertici.size(); i += 3) {
        xmin = std::min<double>(xmin, m.vertici[i]), xmax = std::max<double>(xmax, m.vertici[i]);
        ymax = std::max<double>(ymax, std::abs(m.vertici[i + 1]));
    }
    const double scala = std::min((SAGOMA_W - 2) / (2.0 * ymax), (SAGOMA_H - 2) / (xmax - xmin));
    const auto cx = SAGOMA_W / 2.0;
    const auto riempi = [&](const std::vector<int>& f, std::uint8_t zona) {
        std::vector<std::pair<double, double>> p;
        for (const int i : f) {
            const auto k = static_cast<std::size_t>(i) * 3;
            p.emplace_back(cx + m.vertici[k + 1] * scala, 1.0 + (xmax - m.vertici[k]) * scala);
        }
        std::vector<double> xs;
        for (int y = 0; y < SAGOMA_H; ++y) {
            const double yc = y + 0.5;
            xs.clear();
            for (std::size_t i = 0; i < p.size(); ++i) {
                const auto& [xa, ya] = p[i];
                const auto& [xb, yb] = p[(i + 1) % p.size()];
                if ((ya <= yc && yc < yb) || (yb <= yc && yc < ya)) xs.push_back(xa + (yc - ya) * (xb - xa) / (yb - ya));
            }
            std::sort(xs.begin(), xs.end());
            for (std::size_t i = 0; i + 1 < xs.size(); i += 2)
                for (int x = std::max(static_cast<int>(std::ceil(xs[i] - 0.5)), 0); x <= std::min(static_cast<int>(std::floor(xs[i + 1] - 0.5)), SAGOMA_W - 1); ++x)
                    sagoma_[static_cast<std::size_t>(y) * SAGOMA_W + x] = zona;
        }
    };
    const auto parte_di = [&](int f) -> const Modello::Parte* {
        for (const auto& pt : m.parti)
            if (f >= pt.prima && f <= pt.ultima) return &pt;
        return nullptr;
    };
    // prima tutta la pelle, poi le zone sopra
    for (std::size_t f = 0; f < m.facce.size(); ++f) riempi(m.facce[f], PELLE);
    // i serbatoi: dentro la sagoma, fra le baie e metà ala. I condotti dei motori, dall'ugello in avanti: PROPOSTA anche questi, il modello ha solo gli ugelli
    const double sx0 = -6.0, sx1 = 3.0, sy0 = 1.4, sy1 = 3.6, mx0 = -10.9, mx1 = -4.8, my0 = 0.1, my1 = 1.3;
    for (int y = 0; y < SAGOMA_H; ++y)
        for (int x = 0; x < SAGOMA_W; ++x) {
            const double mx = xmax - (y + 0.5 - 1.0) / scala, ml = (x + 0.5 - cx) / scala, my = std::abs(ml);
            auto& z = sagoma_[static_cast<std::size_t>(y) * SAGOMA_W + x];
            if (z != PELLE) continue;
            if (mx >= sx0 && mx <= sx1 && my >= sy0 && my <= sy1) z = SERBATOI;
            else if (mx >= mx0 && mx <= mx1 && my >= my0 && my <= my1) z = ml < 0.0 ? MOTORE1 : MOTORE2;
        }
    for (std::size_t f = 0; f < m.facce.size(); ++f) {
        const Modello::Parte* pt = parte_di(static_cast<int>(f));
        const std::string& mat = m.materiali[static_cast<std::size_t>(m.materiale_faccia[f])].nome;
        double ym = 0.0;
        for (const int i : m.facce[f]) ym += m.vertici[static_cast<std::size_t>(i) * 3 + 1];
        const bool sinistra = ym < 0.0;
        if (pt && pt->nome.rfind("porta_baia", 0) == 0) riempi(m.facce[f], BAIE);
        else if (pt && (pt->nome.rfind("elevone", 0) == 0 || pt->nome.rfind("timone", 0) == 0)) riempi(m.facce[f], sinistra ? IDRAULICA1 : IDRAULICA2);
        else if (mat == "ugello") riempi(m.facce[f], sinistra ? MOTORE1 : MOTORE2);
    }
    // la torretta è piccola: un quadrato attorno a lei, se no non si vedrebbe
    for (const auto& pt : m.parti)
        if (pt.nome == "torretta") {
            double sx = 0.0;
            int n = 0;
            for (int f = pt.prima; f <= pt.ultima; ++f)
                for (const int i : m.facce[static_cast<std::size_t>(f)]) sx += m.vertici[static_cast<std::size_t>(i) * 3], ++n;
            const int py = static_cast<int>(1.0 + (xmax - sx / std::max(n, 1)) * scala);
            for (int y = py - 2; y <= py + 2; ++y)
                for (int x = static_cast<int>(cx) - 3; x < static_cast<int>(cx) + 3; ++x)
                    if (y >= 0 && y < SAGOMA_H) sagoma_[static_cast<std::size_t>(y) * SAGOMA_W + x] = TORRETTA;
        }
}

void VoloProva::pagina_danni() {
    // La sagoma: tenue dov'è sano, a retino dov'è danneggiato, piena dov'è perso, e lampeggia se brucia. Fosforo e basta: gli MFD sono monocromatici (dossier 02). Accanto,
    // i sistemi della cellula: corrente e apparati hanno la loro pagina
    if (sagoma_.empty()) prepara_sagoma();
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    enum Stato { SANO, DANNO, PERSO };
    int stato[N_ZONE] = {};
    bool brucia[N_ZONE] = {};
    const auto motore = [&](int i, std::string& testo) {
        const auto& mo = sistemi_.motore(i);
        // a sei caratteri, ché stanno accanto alla sagoma: i valori sono nell'elenco
        if (mo.fuoco) testo = "FUOCO";
        else if (aereo_.motore_grippato(i)) testo = "GRIPP.";
        else if (mo.bruciato) testo = "BRUC.";
        else if (mo.riaccensione_s >= 0.0) testo = "ACC.";
        else if (!aereo_.motore_acceso(i)) testo = "SPENTO";
        else if (mo.danneggiato) testo = "DANNO";
        else testo = "OK";
        return mo.fuoco || aereo_.motore_grippato(i) || mo.bruciato ? PERSO : testo == "OK" ? SANO : DANNO;
    };
    const auto idraulica = [&](int i, std::string& testo) {
        const double bar = sistemi_.idraulica_bar(i, aereo_), liv = sistemi_.livello_idraulica(i);
        testo = bar <= 0.0 ? "SECCO" : liv < 1.0 ? "PERDE" : "OK";
        return bar <= 0.0 ? PERSO : liv < 1.0 ? DANNO : SANO;
    };
    std::string testi[N_ZONE];
    stato[MOTORE1] = motore(0, testi[MOTORE1]);
    stato[MOTORE2] = motore(1, testi[MOTORE2]);
    brucia[MOTORE1] = sistemi_.motore(0).fuoco;
    brucia[MOTORE2] = sistemi_.motore(1).fuoco;
    stato[IDRAULICA1] = idraulica(0, testi[IDRAULICA1]);
    stato[IDRAULICA2] = idraulica(1, testi[IDRAULICA2]);
    const double perdita = sistemi_.perdita_kg_s();
    stato[SERBATOI] = perdita > 0.0 ? DANNO : SANO;
    testi[SERBATOI] = perdita > 0.0 ? "PERDE" : "OK";
    stato[PELLE] = sistemi_.moltiplica_sigma() > 1.0 ? DANNO : SANO;
    testi[PELLE] = sistemi_.moltiplica_sigma() > 1.0 ? "×" + numero(sistemi_.moltiplica_sigma(), 0) : "OK";
    stato[TORRETTA] = sistemi_.torretta_guasta() ? PERSO : SANO;
    testi[TORRETTA] = sistemi_.torretta_guasta() ? "GUASTA" : "OK";
    stato[BAIE] = sistemi_.baia_bloccata() ? DANNO : SANO;
    testi[BAIE] = sistemi_.baia_bloccata() ? "APERTA" : "OK";

    const bool spento = passi_ / 20 % 2 != 0;   // il lampeggio di chi brucia
    for (int y = 0; y < SAGOMA_H; ++y)
        for (int x = 0; x < SAGOMA_W; ++x) {
            const std::uint8_t z = sagoma_[static_cast<std::size_t>(y) * SAGOMA_W + x];
            if (z == FUORI) continue;
            // il bordo della zona, un gradino più chiaro: la forma si legge anche da sana
            const auto vicino = [&](int dx, int dy) {
                const int a = x + dx, b = y + dy;
                return a < 0 || b < 0 || a >= SAGOMA_W || b >= SAGOMA_H ? std::uint8_t{FUORI} : sagoma_[static_cast<std::size_t>(b) * SAGOMA_W + a];
            };
            const bool bordo = vicino(1, 0) != z || vicino(-1, 0) != z || vicino(0, 1) != z || vicino(0, -1) != z;
            int g = bordo ? 3 : 1;
            if (stato[z] == DANNO) g = bordo ? 6 : ((x + y) % 2 == 0 ? 5 : 2);
            if (stato[z] == PERSO) g = brucia[z] && spento ? 3 : 7;
            t.pixel(2 + x, 3 + y, static_cast<std::uint8_t>(C + g));
        }
    // le righe, in ordine di sagoma, brillanti se c'è qualcosa
    struct Riga {
        const char* nome;
        ZonaSagoma z;
    };
    static constexpr Riga RIGHE[] = {{"MOT1", MOTORE1}, {"MOT2", MOTORE2}, {"IDR1", IDRAULICA1}, {"IDR2", IDRAULICA2}, {"CARB", SERBATOI}, {"RIVE", PELLE}, {"TORR", TORRETTA}, {"BAIE", BAIE}};
    int y = 3;
    for (const Riga& r : RIGHE) {
        scrivi(60, y, r.nome, stato[r.z] == SANO ? 4 : 6);
        y += 9;
        scrivi(125, y - 9, testi[r.z], stato[r.z] == SANO ? 3 : 7, Allinea::destra);
    }
    scrivi(60, y + 2, "COLPI " + std::to_string(sistemi_.colpi()), 4);
}

void VoloProva::pagina_sau(const Posa&) {
    // l'autopilota: il modo, la quota che tiene e quella vera; poi dove sta andando: il punto della rotta, o il cerchio
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    const ModoSau m = aereo_.modo_sau();
    const auto& s = aereo_.stato();
    static const char* NOMI[5] = {"SPENTO", "ORIZZONTE", "QUOTA", "CIRCUITAZIONE", "ROTTA"};
    scrivi(4, 3, suolo_attivo_ ? (suolo_dura_ ? "RELYEF DUR" : "RELYEF MOR") : "SAU", suolo_attivo_ ? 7 : 5);
    scrivi(124, 3, ippodromo_.attivo ? "IPPODROMO" : suolo_attivo_ && !suolo_automatico() ? "DIRETTORE" : NOMI[static_cast<int>(m)], m == ModoSau::spento && !suolo_attivo_ ? 4 : 7, Allinea::destra);
    t.linea_orizzontale(4, 123, 12, static_cast<std::uint8_t>(C + 3));
    const bool tiene = m == ModoSau::quota || m == ModoSau::rotta || m == ModoSau::circuito;
    const bool sceglie_quota = cerchio_o_ippodromo() && cerchio_regola_ == CERCHIO_QUOTA;
    scrivi(4, 16, suolo_attivo_ ? "SUOLO IMP" : "QUOTA IMP", sceglie_quota ? 7 : 5);
    scrivi(124, 16, suolo_attivo_ ? numero(suolo_h_, 0) + " M" : tiene ? numero(aereo_.quota_impostata(), 0) + " M" : std::string("--"), suolo_attivo_ || tiene ? 7 : 4, Allinea::destra);
    scrivi(4, 26, "QUOTA", 5);
    scrivi(124, 26, numero(s.z, 0) + " M", 6, Allinea::destra);
    scrivi(4, 36, "SUOLO", 5);
    const double suolo = s.z - terreno_.quota(s.x, s.y);
    scrivi(124, 36, numero(suolo, 0) + " M", suolo < 150.0 ? 7 : 6, Allinea::destra);
    scrivi(4, 46, suolo_automatico() ? "VEL IMP" : "INCL", 5);
    scrivi(124, 46, suolo_automatico() ? numero(suolo_v_ * 3.6, 0) : numero(std::abs(aereo_.rollio()), 0), 6, Allinea::destra);
    if (ippodromo_.attivo) {
        const auto& k = ippodromo_;
        static const char* FASI[4] = {"ANDATA", "CURVA", "RITORNO", "CURVA"};
        scrivi(4, 58, FASI[k.fase], 7);
        scrivi(124, 58, numero(std::hypot(s.x - k.x, s.y - k.y) / 1000.0, 1) + " KM", 6, Allinea::destra);
        scrivi(4, 68, "RAGGIO " + numero(k.raggio / 1000.0, 1), cerchio_regola_ == CERCHIO_RAGGIO ? 7 : 5);
        scrivi(124, 68, "LUN " + numero(k.lunghezza / 1000.0, 0), cerchio_regola_ == CERCHIO_LUNGHEZZA ? 7 : 5, Allinea::destra);
        scrivi(4, 78, std::string("VERSO ") + (k.verso >= 0 ? "ORARIO" : "ANTIORARIO"), cerchio_regola_ == CERCHIO_VERSO ? 7 : 5);
    } else if (m == ModoSau::rotta && punto_guida()) {
        const Punto p = *punto_guida();
        scrivi(4, 60, p.id == -2 ? "VERSO LA BASE" : "VERSO " + p.nome, 7);
        scrivi(124, 60, numero(std::hypot(p.x - s.x, p.y - s.y) / 1000.0, 1) + " KM", 6, Allinea::destra);
        const int restano = static_cast<int>(rotta_.size()) - prossimo_ - 1;
        scrivi(4, 72, p.id == -2 ? "CALCOLATORE IN RIT" : "POI " + std::to_string(restano) + " PUNTI", 5);
    } else if (m == ModoSau::circuito) {
        const auto& k = aereo_.circuito();
        scrivi(4, 60, "RAGGIO " + numero(k.raggio / 1000.0, 1), cerchio_regola_ == CERCHIO_RAGGIO ? 7 : 5);
        scrivi(124, 60, numero(std::hypot(s.x - k.x, s.y - k.y) / 1000.0, 1) + " KM", 6, Allinea::destra);
        scrivi(4, 72, std::string("VERSO ") + (k.verso >= 0 ? "ORARIO" : "ANTIORARIO"), cerchio_regola_ == CERCHIO_VERSO ? 7 : 5);
    } else if (m == ModoSau::spento) {
        scrivi(4, 60, "ROT: SEGUE IL PIANO", 5);
        scrivi(4, 72, "QUO: TIENE LA QUOTA", 5);
    } else if (m == ModoSau::quota) {
        scrivi(4, 60, "ALI LIVELLATE", 6);
    }
}

std::string VoloProva::testo_firma(double sigma_m2) {
    // la firma sulla pagina RCS, al più cinque lettere: due decimali sotto il metro quadro, uno fino a cento, poi interi, fino a 99999
    if (sigma_m2 < 1.0) return numero(sigma_m2, 2);
    if (sigma_m2 < 99.95) return numero(sigma_m2, 1);
    return numero(std::min(sigma_m2, 99999.0), 0);
}

void VoloProva::pagina_rcs(const Posa& a) {
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g)); };
    t.riempi(static_cast<std::uint8_t>(C));
    // la σ in banda X per settore di 30°, in scala logaritmica, con le configurazioni di adesso (come l'indicatore di
    // firma): dritta in alto la prua
    const int cx = 26, cy = 26, raggio = 23;
    unsigned conf = 0;
    if (const int k = firma_.indice_configurazione("torretta_fuori"); k >= 0 && (torretta_fuori_ || torretta_moto_ > 0.0)) conf |= 1u << k;
    if (const int k = firma_.indice_configurazione("baie_aperte"); k >= 0 && (baie_aperte_ || baie_moto_ > 0.0)) conf |= 1u << k;
    if (const int k = firma_.indice_configurazione("sportello_cannone"); k >= 0 && sportello_ > 0.0) conf |= 1u << k;
    conf |= firma_configurazione();
    for (int i = 0; i < 12; ++i) {
        const double val = firma_.sigma(10.0, i * 30.0 > 180.0 ? i * 30.0 - 360.0 : i * 30.0, -5.0, conf) * sistemi_.moltiplica_sigma();
        const double lung = std::clamp((std::log10(std::max(val, 1e-3)) + 2.0) / 3.6, 0.05, 1.0) * (raggio - 2);
        for (int k = -12; k <= 12; k += 3) {
            const double an = (i * 30 + k) * G;
            t.linea(cx, cy, cx + static_cast<int>(std::lround(std::sin(an) * lung)), cy - static_cast<int>(std::lround(std::cos(an) * lung)),
                    static_cast<std::uint8_t>(C + (val < 0.1 ? 3 : val < 2.0 ? 5 : 7)));
        }
    }
    for (int k = 0; k < 48; ++k) {
        const double an = k * std::numbers::pi / 24.0;
        t.pixel(cx + static_cast<int>(std::lround(std::sin(an) * raggio)), cy - static_cast<int>(std::lround(std::cos(an) * raggio)),
                static_cast<std::uint8_t>(C + 4));
    }
    scrivi(56, 3, "FIRMA  X", 6);
    {
        // 0.81: la porta laterale aperta dal trapezio, a baie principali chiuse (solo disegno)
        const bool porta_lat = regole_.aria_aria_081 && trapezio_aperto() && !baie_aperte_ && baie_moto_ <= 0.0;
        scrivi(56, 15, porta_lat ? "PORTA LAT." : baie_aperte_ || baie_moto_ > 0.0 ? "BAIE APERTE" : "BAIE CHIUSE", baie_aperte_ || baie_moto_ > 0.0 || porta_lat ? 7 : 5);
    }
    scrivi(56, 27, torretta_fuori_ || torretta_moto_ > 0.0 ? "TORR FUORI" : "TORR DENTRO", torretta_fuori_ || torretta_moto_ > 0.0 ? 7 : 5);
    // la σ che mostriamo ora ai radar accesi, i più vicini per primi
    struct Riga {
        double dist, sigma;
        std::string nome;
    };
    std::vector<Riga> righe;
    if (difesa_)
        for (const auto& rp : difesa_->radar()) {
            const Radar& rd = *rp;
            if (!rd.acceso()) continue;
            const double dx = rd.x() - a.x, dy = rd.y() - a.y, dist = std::hypot(dx, dy);
            const double ril = std::atan2(dx, dy) / G - a.prua, el = std::atan2(rd.z() - a.z, dist) / G;
            righe.push_back({dist, firma_.sigma(rd.dati().f_ghz, std::remainder(ril, 360.0), el - a.becc, conf) * sistemi_.moltiplica_sigma(), sigla_radar(rd.dati().nome)});
        }
    std::sort(righe.begin(), righe.end(), [](const Riga& p, const Riga& q) { return p.dist < q.dist; });
    // 0.80: il proprio radar in emissione, in testa: è la cosa che si sente di più
    const bool izl = radar_bordo_emette();
    if (izl) scrivi(4, 52, std::string("РЛС IN EMISSIONE") + (radar_bordo_ridotto() ? " 1/3" : ""), (passi_ / 20) % 2 == 0 ? 7 : 5);
    if (righe.empty()) {
        scrivi(4, izl ? 70 : 61, "NESSUN RADAR NOTO", 4);
    } else {
        // 0.80.1 (D44): la colonna KM sei punti più a sinistra e la firma con al più cinque lettere (`testo_firma`): fra le due resta sempre
        // almeno una lettera vuota. Fino alla 0.80.0 «2436,2» arrivava a toccare i chilometri («PAR 102436,2»)
        fosforo_.disegna(t, RCS_COLONNA_KM, 41, "KM", static_cast<std::uint8_t>(C + 4), Allinea::destra);
        fosforo_.disegna(t, RCS_COLONNA_M2, 41, "M²", static_cast<std::uint8_t>(C + 4), Allinea::destra);
    }
    for (std::size_t i = 0; i < std::min<std::size_t>(righe.size(), izl ? 3 : 4); ++i) {
        const auto& r = righe[i];
        const int y = (izl ? 61 : 52) + static_cast<int>(i) * 9;
        scrivi(4, y, r.nome, 6);
        fosforo_.disegna(t, RCS_COLONNA_KM, y, numero(r.dist / 1000.0, 0), static_cast<std::uint8_t>(C + 5), Allinea::destra);
        fosforo_.disegna(t, RCS_COLONNA_M2, y, testo_firma(r.sigma), static_cast<std::uint8_t>(C + (r.sigma < 0.1 ? 5 : 7)), Allinea::destra);
    }
}

void VoloProva::pagina_avionica() {
    // corrente, apparati e lancette. A batteria l'MFD è nero come il resto: restano l'Ekran e le spie
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    const auto parola = [&](Avionica::Apparato a) {
        if (a < Avionica::N_INTERRUTTORI && !avionica_.inserito(a)) return std::string("OFF");
        if (avionica_.stato(a) == Avionica::Stato::spento) return std::string("FUORI");
        if (avionica_.stato(a) == Avionica::Stato::a_tratti) return std::string("TRATTI");
        if (a == Avionica::inerziale && avionica_.allineamento_perso()) return std::string("DERIVA");
        if (a == Avionica::pitot && avionica_.pitot_ghiacciato()) return std::string("GHIACCIO");
        return std::string("OK");
    };
    struct Voce {
        const char* nome;
        Avionica::Apparato a;
    };
    // gli interruttori; le lancette, che non ne hanno, stanno sulla loro pagina
    static constexpr Voce APPARATI[] = {{"GEN1", Avionica::gen1}, {"GEN2", Avionica::gen2}, {"INS", Avionica::inerziale}, {"CALC", Avionica::calcolatore}, {"RALT", Avionica::radioaltimetro}, {"RELY", Avionica::relyef}, {"SAU", Avionica::sau}, {"HUD", Avionica::hud}, {"MFDS", Avionica::mfd_sinistro}, {"MFDD", Avionica::mfd_destro}, {"SPO", Avionica::spo15}, {"RSBN", Avionica::rsbn}, {"ARK", Avionica::ark}, {"DOPP", Avionica::doppler}, {"RMET", Avionica::radar_meteo}};
    static constexpr Voce LANCETTE[] = {{"PITOT", Avionica::pitot}, {"STATICA", Avionica::statica}, {"GIROSCOPIO", Avionica::giroscopio}, {"ACCELEROM", Avionica::accelerometro}, {"BUSSOLA", Avionica::bussola}};
    scrivi(3, 3, "BUS", 6);
    scrivi(61, 3, avionica_.bus() ? "OK" : avionica_.su_batteria() ? numero(avionica_.batteria_s() / 60.0, 0) + " MIN" : "OFF", avionica_.bus() ? 5 : 7, Allinea::destra);
    if (avionica_.errore_nav_m() > 0.0) scrivi(125, 3, "ERR " + numero(avionica_.errore_nav_m() / 1000.0, 1), 7, Allinea::destra);
    t.linea_orizzontale(3, 125, 12, static_cast<std::uint8_t>(C + 3));
    if (avi_lancette_) {
        int y = 15;
        for (const Voce& v : LANCETTE) {
            const bool male = parola(v.a) != "OK";
            scrivi(3, y, v.nome, male ? 6 : 4);
            scrivi(125, y, parola(v.a), male ? 7 : 3, Allinea::destra);
            y += 10;
        }
        return;
    }
    int k = 0;
    for (const Voce& v : APPARATI) {
        const int xs = k % 2 == 0 ? 3 : 66, yv = 14 + (k / 2) * 9;
        const bool male = parola(v.a) != "OK";
        if (k == avi_scelto_) t.rettangolo_pieno(xs - 1, yv - 1, 61, 9, static_cast<std::uint8_t>(C + 2));
        scrivi(xs, yv, v.nome, male ? 6 : 4);
        scrivi(xs + 59, yv, parola(v.a), male ? 7 : 3, Allinea::destra);
        ++k;
    }
}

void VoloProva::disegna_pagina(Tela& t, const Rettangolo& r, int mfd, const Posa& a) {
    // un MFD muto è nero
    if (!avionica_.funziona(mfd == 0 ? Avionica::mfd_sinistro : Avionica::mfd_destro)) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, blocco::NERI);
        return;
    }
    if (mfd == 0) {
        if (pagina_[0] == NAV) pagina_nav(a);
        else if (pagina_[0] == PIAN) pagina_piano();
        else if (pagina_[0] == SAU) pagina_sau(a);
        else if (pagina_[0] == MET) pagina_radar_meteo();
        else if (pagina_[0] == VOZD) pagina_aria();   // 0.78
        else if (pagina_[0] == FASC) pagina_fasc();   // 1.3.0
        else pagina_rcs(a);
    } else {
        if (pagina_[1] == ARMA) regole_.aggancio_076 ? pagina_arma_076() : pagina_arma();
        else if (pagina_[1] == LASER) regole_.guidate_077 ? pagina_laser_077() : pagina_laser();   // 0.77: coi codici
        else if (pagina_[1] == REG) pagina_reg();
        else if (pagina_[1] == BERS) pagina_bersagli();
        else if (pagina_[1] == FOTO) pagina_foto();
        else if (pagina_[1] == CONF) pagina_conf();
        else if (pagina_[1] == RIC) pagina_ric();   // 1.2.0
        else if (stat_avionica_) pagina_avionica();
        else if (stat_sagoma_) pagina_danni();
        else pagina_stato(a);
    }
    // nell'MFD pixel per pixel; a pieno schermo al multiplo intero più grande che entra, centrata
    const int k = std::max(std::min(r.w / 128, r.h / 90), 1);
    const int x0 = r.x + (r.w - 128 * k) / 2, y0 = r.y + (r.h - 90 * k) / 2;
    if (k > 1) t.rettangolo_pieno(r.x, r.y, r.w, r.h, static_cast<std::uint8_t>(mfd == 0 ? blocco::HUD : blocco::AMBRA));
    for (int y = 0; y < 90 * k; ++y) {
        const std::uint8_t* da = pagina_tela_.riga(y / k);
        std::uint8_t* su = t.riga(y0 + y) + x0;
        for (int x = 0; x < 128 * k; ++x) su[x] = da[x / k];
    }
}

void VoloProva::disegna_ingrandimento(Tela& t) {
    // i pixel della sorgente raddoppiati senza filtri (telaio §4.1); poi la cornice e il nome con l'uscita
    const Rettangolo& so = ingr_.sorgente;
    const Rettangolo& fi = ingr_.finestra;
    std::vector<std::uint8_t> copia(static_cast<std::size_t>(so.w) * so.h);
    for (int y = 0; y < so.h; ++y) std::copy_n(t.riga(so.y + y) + so.x, so.w, copia.begin() + static_cast<std::ptrdiff_t>(y) * so.w);
    for (int y = 0; y < fi.h; ++y) {
        const std::uint8_t* da = copia.data() + static_cast<std::ptrdiff_t>(y / 2) * so.w;
        std::uint8_t* su = t.riga(fi.y + y) + fi.x;
        for (int x = 0; x < fi.w; ++x) su[x] = da[x / 2];
    }
    t.togli_ritaglio();
    t.cornice(fi.x, fi.y, fi.w, fi.h, blocco::NERI + 6);
    if (fi.x > 0 || fi.y > 0) t.cornice(std::max(fi.x - 1, 0), std::max(fi.y - 1, 0), std::min(fi.w + 2, LARGHEZZA_TELA), std::min(fi.h + 2, ALTEZZA_TELA), blocco::NERI);
    static const std::map<std::string, const char*, std::less<>> NOMI = {
        {"mfd_s", "MFD SINISTRO"}, {"mfd_d", "MFD DESTRO"}, {"volo", "STRUMENTI DI VOLO"}, {"minacce", "MINACCE E FIRMA"},
        {"palpebra", "PALPEBRA"}, {"motori", "CARBURANTE E ANTINCENDIO"}, {"armi", "ARMI E CARRELLO"}, {"riserva", "STRUMENTI DI RISERVA"}, {"quadro_motori", "MOTORI"}, {"quadro_armi", "ARMI E SAU"}};
    const auto it = NOMI.find(ingr_.zona);
    const std::string testo = std::string(it != NOMI.end() ? it->second : "CONSOLE") + " ×2 · ESC TORNA";
    const int w = b7_.misura(testo) + 6, y = fi.y >= 11 ? fi.y - 11 : fi.y + fi.h;
    if (y + 11 <= ALTEZZA_TELA) {
        t.rettangolo_pieno(fi.x, y, w, 11, blocco::NERI);
        b7_.disegna(t, fi.x + 3, y + 2, testo, blocco::NERI + 6);
    }
}

}  // namespace prizrak
