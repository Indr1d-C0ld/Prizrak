// Aggancio e puntamento nel volo (nodo 76, regola aggancio_076; docs/08_progetto_puntamento_e_cannone.md §3, §5, §7 e la riga 76 del §8). La
// catena d'aggancio (app/aggancio.*) legge la torretta senza cambiarla; il cursore dell'HUD in ATT-ZEM, l'aggancio dall'HUD e la FOTO; i
// selettori (stazione, ВПУ, ВОЗД.–ЗЕМЛЯ, modo del cannone, modo di sgancio, spoletta, ВЗРЫВ–НЕВЗРЫВ), il grilletto a due scatti con lo
// sportello in AUTO; lo sgancio armato delle bombe libere e frenate del carico, con l'indice e il consenso fatti volando la bomba del gioco
// nell'aria che il calcolatore conosce: il vento misurato da Doppler e inerziale, col loro errore. ПР, ОТВ e la voce di bordo.
// Il cannone spara col nodo 79: qui il grilletto apre lo sportello e lo dice.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;

bool non_guidata(const DatiArma& d) { return d.tipo == TipoArma::bomba || d.tipo == TipoArma::frenata; }
bool aria_aria(const DatiArma& d) { return d.tipo == TipoArma::missile && (d.guida == TipoGuida::ir || d.guida == TipoGuida::sar); }
bool ha_ritardata(const DatiArma& d) { return std::find(d.sp.modi.begin(), d.sp.modi.end(), "ritardata") != d.sp.modi.end(); }

}  // namespace

VoloProva::ModoHud VoloProva::modo_hud() const {
    const bool att = torretta_fuori() && !sistemi_.torretta_guasta();
    if (!regole_.aggancio_076) return att ? ModoHud::att : ModoHud::nav;
    if (griglia_) return ModoHud::setka;
    if (primo_scatto_) return ModoHud::vpu;
    if (regole_.sensori_078 && sensori_dati_ && modo_vicino_ != ModoVicino::nessuno) return ModoHud::att_voz;   // 0.78: un modo di combattimento vicino porta l'HUD in ATT-VOZ
    const ArmaScelta a = arma_scelta();
    if (a.cannone) return aria_ ? ModoHud::att_voz : ModoHud::att_zem;
    if (a.v && regole_.guidate_077 && famiglia(a.v->d) == Famiglia::antiradar) return ModoHud::prg;   // 0.77: il localizzatore sull'HUD
    // 0.80: il radar che emette porta l'HUD in ATT-VOZ, salvo con la torretta fuori: l'attacco a terra in corso viene prima (PROPOSTA DI GIOCO)
    if (radar_bordo_emette() && !att) return ModoHud::att_voz;
    if (a.v) return aria_aria(a.v->d) ? ModoHud::att_voz : ModoHud::att_zem;
    if (!baie_dati_ && kab_ && kab_rimaste_ > 0) return ModoHud::att_zem;
    return att ? ModoHud::att_zem : ModoHud::nav;
}

VoloProva::ArmaScelta VoloProva::arma_scelta() const {
    ArmaScelta r;
    const int st = std::clamp(stazione(), 0, 3);
    if (st == 3) {
        r.cannone = true;
        return r;
    }
    if (!regole_.carico_075 || !baie_dati_) {
        if (kab_ && kab_rimaste_ > 0) r.baia = kab_rimaste_ >= 2 ? 0 : 1, r.v = armeria_.trova("kab500l");
        return r;
    }
    // la stazione scelta; se è vuota la prossima che ha qualcosa, B1, B2, poi le laterali: così dopo la prima KAB tocca alla seconda
    const int da = st == 2 ? 2 : st;
    for (int k = 0; k < 4; ++k) {
        const auto i = static_cast<std::size_t>((da + k) % 4);
        const CaricoBaia& b = carico_montato_.baie[i];
        if (!b.arma.empty() && vive_[i] > 0)
            if (const Armeria::Voce* v = armeria_.trova(b.arma)) {
                r.baia = static_cast<int>(i), r.v = v;
                return r;
            }
    }
    return r;
}

int VoloProva::in_stazione(const ArmaScelta& a) const {
    if (!a.v || a.baia < 0) return 0;
    if (!baie_dati_) return kab_rimaste_;
    int n = 0;
    for (std::size_t i = 0; i < 4; ++i)
        if (carico_montato_.baie[i].arma == a.v->id && (static_cast<int>(i) == a.baia || (a.baia >= 2 && i >= 2))) n += vive_[i];
    return n;
}

bool VoloProva::kab_scelta() const {
    if (!regole_.aggancio_076 || !regole_.carico_075 || !baie_dati_) return true;
    const ArmaScelta a = arma_scelta();
    // dalla 0.77 anche la KAB-1500L: la stessa guida, con la sua finestra (08 §3.7.2)
    return a.v && (a.v->id == "kab500l" || (regole_.guidate_077 && a.v->id == "kab1500l"));
}

const DatiArma* VoloProva::bomba_laser() const {
    if (regole_.guidate_077 && regole_.aggancio_076 && regole_.carico_075 && baie_dati_ && kab1500_prudente_) {
        const ArmaScelta a = arma_scelta();
        if (a.v && a.v->id == "kab1500l") return &a.v->d;
    }
    return kab_;
}

const DatiArma* VoloProva::bomba_laser_prudente() const { return bomba_laser() == kab_ ? kab_prudente_ : kab1500_prudente_.get(); }

int VoloProva::laser_rimaste() const { return bomba_laser() == kab_ ? kab_rimaste_ : in_stazione(arma_scelta()); }

const DatiArma* VoloProva::arma_indice() const {
    if (!regole_.aggancio_076 || kab_scelta()) return bomba_laser() && laser_rimaste() > 0 ? bomba_laser() : nullptr;
    const ArmaScelta a = arma_scelta();
    return a.v && non_guidata(a.v->d) ? &a.v->d : nullptr;
}

LetturaTorretta VoloProva::lettura_torretta() const {
    LetturaTorretta l;
    l.fuori = torretta_fuori();
    l.guasta = sistemi_.torretta_guasta();
    l.punto = punto_.has_value();
    l.su_oggetto = punto_ && insegue_ == Insegue::punto && oggetto_.has_value();
    l.asservita = asservito_.has_value();
    l.laser = macchia_.has_value();
    l.memoria_s = memoria_s_;
    if (const auto& p = punto_ ? punto_ : asservito_) l.x = (*p)[0], l.y = (*p)[1], l.z = (*p)[2];
    if (l.su_oggetto && oggetto_->mezzo >= 0 && colonne_) {
        const auto& mz = colonne_->mezzi()[static_cast<std::size_t>(oggetto_->mezzo)];
        l.vx = mz.vx, l.vy = mz.vy;
    }
    if (asservito_ && bersaglio_scelto_ >= 0 && bersaglio_scelto_ < static_cast<int>(lista_bersagli().size())) {
        const VoceLista& b = lista_bersagli()[static_cast<std::size_t>(bersaglio_scelto_)];
        l.errore_m = std::hypot(b.err_x, b.err_y);
    }
    return l;
}

Designato VoloProva::designato() const {
    // 0.81 (D36): un solo bersaglio designato, di terra o d'aria, e ogni arma prende da qui. Il genere è quello che serve all'arma che si sta
    // puntando: un missile aria-aria, o il cannone su ВОЗД., l'aria; le bombe, le guidate aria-superficie e il cannone su ЗЕМЛЯ, la terra. Mai
    // dell'altro genere: un bersaglio d'aria non passa a un'arma di terra, né il contrario (08 §3.5: sono limiti veri). A regola spenta, e sempre
    // quando il designato è di terra, è quello di prima
    if (!regole_.aria_aria_081) return designato_terra();
    const ArmaScelta a = arma_scelta();
    const bool cannone = a.cannone || primo_scatto_;
    return designato_unico(cannone ? aria_ : a.v && aria_aria(a.v->d));
}

Designato VoloProva::designato_unico(bool vuole_aria) const {
    if (!vuole_aria) return designato_terra();
    Designato aria;
    if (const auto t = traccia_aria()) {
        aria.valido = true;
        aria.da = t->sorgente;   // IRST, o dal nodo 80 il radar
        aria.genere = Genere::aria;
        aria.x = t->x, aria.y = t->y, aria.z = t->z;
        aria.errore_m = t->distanza == Distanza::misurata ? t->errore_m : -1.0;   // −1: la direzione sola
    }
    return aria;
}

Designato VoloProva::designato_cannone() const {
    // il cannone prende il designato del genere del suo selettore ВОЗД.–ЗЕМЛЯ
    return designato_unico(aria_);
}

Designato VoloProva::designato_terra() const {
    Designato d;
    if (torretta_fuori() && !sistemi_.torretta_guasta() && (punto_ || asservito_)) {
        const Traccia t = traccia_torretta_ora();
        d.valido = true;
        d.da = punto_ ? Sorgente::torretta : Sorgente::lista;
        d.x = t.x, d.y = t.y, d.z = t.z;
        d.errore_m = t.errore_m;
        d.voce = bersaglio_scelto_;
        return d;
    }
    if (designato_hud_) return *designato_hud_;
    return d;
}

bool VoloProva::cursore_attivo() const {
    // «il comando va dove si guarda» (08 §5.1, concept 02 §4.5): nel cockpit frontale in ATT-ZEM si guarda l'HUD, salvo che l'MFD destro mostri
    // l'immagine della torretta fuori: allora si guarda lei, e il comando resta suo (PROPOSTA DI GIOCO). Dopo l'aggancio dall'HUD la pagina torna TV
    const bool guarda_la_tv = torretta_fuori() && pagina_[1] == TV && avionica_.funziona(Avionica::mfd_destro);
    // in ПРГ (0.77) il cursore sceglie il radar: lì la TV non conta
    const ModoHud m = modo_hud();
    // in ATT-VOZ (0.78) il cursore sceglie la traccia d'aria o porta il cerchio di ОПТ; in ШЛЕМ il brandeggio è dell'anello del casco
    const bool aria = m == ModoHud::att_voz && regole_.sensori_078 && sensori_dati_ && modo_vicino_ != ModoVicino::shlem;
    return regole_.aggancio_076 && vista_ == "frontale" && avionica_.funziona(Avionica::hud) && ((m == ModoHud::att_zem && !guarda_la_tv) || m == ModoHud::prg || aria);
}

bool VoloProva::voce_in_vista(const VoceLista& b, double& az, double& el, double& dist) const {
    const auto& s = aereo_.stato();
    const double bx = b.x + b.err_x, by = b.y + b.err_y, bz = terreno_.quota(bx, by);
    const double dx = bx - s.x, dy = by - s.y, dz = bz - s.z;
    dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (dist < 1.0) return false;
    const auto c = aereo_.verso_corpo({dx / dist, dy / dist, dz / dist});
    if (c[0] < 0.1) return false;
    az = std::atan2(c[1], c[0]) / G;
    el = std::atan2(-c[2], c[0]) / G;
    return true;
}

std::vector<VoceHud> VoloProva::voci_hud() const {
    // gli stessi rombi che disegna l'HUD (volo_hud.cpp): con un filtro, i sei più vicini di quel tipo entro 40 km; e lo scelto. In ПРГ i radar sentiti
    if (modo_hud() == ModoHud::prg) return emettitori_hud();
    if (modo_hud() == ModoHud::att_voz && regole_.sensori_078 && sensori_dati_) return tracce_hud();   // 0.78: le tracce dell'IRST
    std::vector<VoceHud> r;
    const auto& s = aereo_.stato();
    const auto& lista = lista_bersagli();
    const auto aggiungi = [&](int i) {
        VoceHud v;
        v.voce = i;
        if (voce_in_vista(lista[static_cast<std::size_t>(i)], v.az, v.el, v.distanza_m)) r.push_back(v);
    };
    if (filtro_lista_ != FILTRO_TUTTI) {
        int segnati = 0;
        for (const int i : vista_lista()) {
            if (i == bersaglio_scelto_) continue;
            const VoceLista& b = lista[static_cast<std::size_t>(i)];
            if (segnati >= 6 || std::hypot(b.x + b.err_x - s.x, b.y + b.err_y - s.y) > 40000.0) break;
            ++segnati;
            aggiungi(i);
        }
    }
    if (bersaglio_scelto_ >= 0 && bersaglio_scelto_ < static_cast<int>(lista.size())) aggiungi(bersaglio_scelto_);
    return r;
}

void VoloProva::comando_aggancio_hud() {
    // 08 §5.1: col cursore su un rombo, AGGANCIO. Terra e torretta fuori: si asserve alla voce e prova l'aggancio, area e poi punto, con le
    // regole di oggi. Torretta dentro: la voce diventa il designato, con l'errore della lista. Senza rombo sotto il cursore il tasto resta
    // quello della torretta (due tocchi la liberano); a torretta dentro designa il punto del terreno sotto il cursore
    const auto& s = aereo_.stato();
    if (modo_hud() == ModoHud::prg) {
        // ПРГ (08 §3.7.3): il radar sotto il cursore diventa quello agganciato; senza, si lascia quello di prima
        if (voce_cursore_ < 0) {
            if (emettitore_ >= 0) annota("ПРГ: AGGANCIO LASCIATO");
            else annota("ПРГ: NESSUN RADAR SOTTO IL CURSORE");
            emettitore_ = -1;
            return;
        }
        emettitore_ = voce_cursore_;
        const Emettitore* e = localizzatore_.trova(emettitore_);
        annota("ПРГ: AGGANCIATO, BANDA " + (e ? e->banda : std::string("?")) + (e && e->tipo == 'X' ? ", ONDA CONTINUA" : ""));   // corta: sull'HUD stanno 40 lettere
        return;
    }
    if (voce_cursore_ < 0) {
        if (torretta_fuori()) {
            comando_aggancio();
            return;
        }
        const double ca = std::cos(cursore_.el * G);
        const auto d = aereo_.verso_mondo({ca * std::cos(cursore_.az * G), ca * std::sin(cursore_.az * G), -std::sin(cursore_.el * G)});
        if (const auto p = punto_a_terra({s.x, s.y, s.z - 2.0}, d)) {
            Designato q;
            q.valido = true, q.da = Sorgente::hud, q.x = (*p)[0], q.y = (*p)[1], q.z = (*p)[2];
            // la distanza dalla quota e dall'angolo: l'errore cresce col radente (STIMA: 1 m per ogni 100 m di distanza, più 10 m)
            q.errore_m = 10.0 + 0.01 * std::hypot((*p)[0] - s.x, (*p)[1] - s.y);
            designato_hud_ = q;
            annota("DESIGNATO DALL'HUD: TORRETTA DENTRO");
        } else {
            annota("DESIGNAZIONE: IL CURSORE NON TOCCA TERRA");
        }
        return;
    }
    const auto& lista = lista_bersagli();
    const VoceLista& b = lista[static_cast<std::size_t>(voce_cursore_)];
    bersaglio_scelto_ = voce_cursore_;
    const PassaggioSensori p = passaggio(Sorgente::hud, Sorgente::torretta, Genere::terra);
    const double bx = b.x + b.err_x, by = b.y + b.err_y, bz = terreno_.quota(bx, by);
    if (p.possibile && torretta_fuori() && !sistemi_.torretta_guasta()) {
        // il punto nel brandeggio? Gli angoli come in stabilizza_torretta
        const double dx = bx - s.x, dy = by - s.y, dz = bz - (s.z - 2.0), n = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
        const auto c = aereo_.verso_corpo({dx / n, dy / n, dz / n});
        const double az = std::asin(std::clamp(c[1], -1.0, 1.0)) / G, el = -std::atan2(c[2], c[0]) / G;
        const LimitiTorretta& l = torretta_.limiti();
        if (az < l.az_min || az > l.az_max || el < l.el_min || el > l.el_max) {
            annota("AGGANCIO: " + b.nome + " FUORI DAL BRANDEGGIO");
            return;
        }
        designato_hud_.reset();
        asservi_a_scelto();
        if (asservito_) {
            aggancio_hud_ = 1;
            aggancio_hud_s_ = 0.0;
        }
        return;
    }
    Designato q;
    q.valido = true, q.da = Sorgente::lista, q.x = bx, q.y = by, q.z = bz, q.errore_m = std::hypot(b.err_x, b.err_y), q.voce = voce_cursore_;
    designato_hud_ = q;
    annota(sistemi_.torretta_guasta() ? "TORRETTA GUASTA: DESIGNATO " + b.nome : "TORRETTA DENTRO: DESIGNATO " + b.nome);
}

void VoloProva::passo_puntamento(const ComandiBanco& c, double dt) {
    const double ora = static_cast<double>(passi_) / 60.0;
    // i selettori al fronte; il grilletto e il primo scatto tenuti: il primo istante del grilletto è il primo scatto (08 §5.5)
    if (c.griglia) griglia_ = !griglia_;
    // ВС, ОПТ, ШЛЕМ, Фи0 e l'interrogazione IFF sono del nodo 78 (passo_sensori): a regola spenta, come alla 0.77
    const bool sensori = regole_.sensori_078 && sensori_dati_;
    if (c.modo_vicino && !sensori) non_collegato("COMBATTIMENTO VICINO");
    if (c.iff && !sensori) non_collegato("INTERROGAZIONE IFF");
    const bool premuto = c.grilletto && !grilletto_;
    grilletto_ = c.grilletto;
    primo_scatto_ = (c.primo_scatto || c.grilletto) && avionica_.bus();
    if (premuto) {
        if (!armamento_) annota("CANNONE: ARMAMENTO DISINSERITO");
        else if (aereo_.a_terra()) annota("CANNONE: CARRELLO COMPRESSO");
        else if (!vpu_) annota("CANNONE: VPU SPENTO");
        else if (!vpu_pronto()) annota("CANNONE: VPU NON ANCORA PRONTO");
        else if (sportello_modo_ == 0) annota("CANNONE: SPORTELLO CHIUSO");
        else if (!cannone_attivo()) non_collegato("TIRO DEL CANNONE");
        else if (cannone_.esploso()) annota("CANNONE: FUORI USO");
        else if (cannone_.fermo()) annota("CANNONE: FERMO FINO AL RIENTRO");
        else if (cannone_.colpi() <= 0) annota("CANNONE: NESSUN COLPO");
        else if (cannone_.in_pausa()) annota("CANNONE: PAUSA, CANNA CALDA");
        else if (cannone_.blocco_s() > 0.0 && avionica_.funziona(Avionica::calcolatore)) annota("CANNONE: " + numero(cannone_.blocco_s(), 1) + " S ALLA PROSSIMA RAFFICA");
    }
    if (vpu_ && avionica_.bus()) vpu_s_ = std::min(vpu_s_ + dt, VPU_S);
    if (!vpu_ || !avionica_.bus()) vpu_s_ = 0.0;
    // lo sportello in AUTO si apre al primo scatto e si richiude 2 s dopo averlo lasciato (decisione 5); CHIUSO non si apre, APERTO resta aperto
    if (primo_scatto_) sportello_auto_s_ = SPORTELLO_AUTO_S;
    else sportello_auto_s_ = std::max(0.0, sportello_auto_s_ - dt);

    // il vento del calcolatore, una volta al secondo: la stessa cadenza del vento che sente l'aereo
    if (passi_ % 60 == 0) {
        const auto& s = aereo_.stato();
        const auto va = aereo_.verso_mondo({s.u, s.v, s.w});
        vento_mis_.misura(aereo_.vento(), {va[0], va[1]}, avionica_.funziona(Avionica::doppler), avionica_.funziona(Avionica::inerziale), 1.0);
        ambiente_misurato_.temperatura = ambiente_.temperatura;
        ambiente_misurato_.vento_est = {}, ambiente_misurato_.vento_nord = {};
        if (vento_mis_.noto()) {
            const auto w = vento_mis_.vento();
            ambiente_misurato_.vento_est.x = {0.0, 20000.0}, ambiente_misurato_.vento_est.y = {w[0], w[0]};
            ambiente_misurato_.vento_nord.x = {0.0, 20000.0}, ambiente_misurato_.vento_nord.y = {w[1], w[1]};
        }
    }

    // l'aggancio dall'HUD in corso: quando la torretta è arrivata sulla voce, area; poi il punto, oltre il mezzo secondo del doppio tocco
    if (aggancio_hud_ > 0) {
        aggancio_hud_s_ += dt;
        if (aggancio_hud_ == 1 && !asservito_) {
            aggancio_hud_ = 0;   // il pilota l'ha mossa, o si è agganciata da sé
        } else if (aggancio_hud_ == 1) {
            const bool arrivata = std::abs(torretta_.az() - torretta_.az_obiettivo()) < 0.3 && std::abs(torretta_.el() - torretta_.el_obiettivo()) < 0.3;
            if (arrivata || aggancio_hud_s_ > 4.0) {
                comando_aggancio();
                aggancio_hud_ = punto_ ? 2 : 0;
                aggancio_hud_s_ = 0.0;
            }
        } else if (aggancio_hud_s_ > 0.6) {
            if (punto_ && insegue_ == Insegue::area) comando_aggancio();
            aggancio_hud_ = 0;
        }
    }
    if (designato_hud_ && torretta_fuori() && (punto_ || asservito_)) designato_hud_.reset();   // la torretta ha preso il suo posto

    // AGGANCIO PERSO: la memoria è finita senza che il pilota toccasse niente
    const StatoTraccia st = traccia_torretta_ora().stato;
    if (stato_torretta_prima_ == StatoTraccia::memoria && st == StatoTraccia::cerca && !c.aggancio) voce_.chiedi(Frase::aggancio_perso, ora);
    stato_torretta_prima_ = st;
    voce_.passo(ora);
}

void VoloProva::sgancio_libero(const ArmaScelta& a) {
    const auto& s = aereo_.stato();
    const double sul_terreno = s.z - terreno_.quota(s.x, s.y);
    (void)sul_terreno;
    if (!armamento_) {
        annota("SGANCIO NEGATO: ARMAMENTO DISINSERITO");
        return;
    }
    if (aereo_.a_terra()) {
        annota("SGANCIO NEGATO: CARRELLO COMPRESSO");
        return;
    }
    if (serie_.attiva || sgancio_libero_chiesto_) return;
    // quante: una, due, quattro o tutte quelle della baia (le laterali insieme); una ogni 0,1 s
    static constexpr int QUANTE[3] = {1, 2, 4};
    const int nella_stazione = in_stazione(a);
    serie_.restano = modo_sgancio_ >= 3 ? nella_stazione : std::min(QUANTE[modo_sgancio_], nella_stazione);
    serie_.baia = a.baia;
    serie_.arma = a.v->id;
    serie_.prossimo_s = 0.0;
    sgancio_libero_chiesto_ = true;
    if (!baie_aperte_) {
        baie_aperte_ = true;
        baie_moto_ = BAIE_S;
        chiudi_baie_tra_ = 1.0;
    }
}

void VoloProva::serie_passo(const std::array<double, 3>& vel, const std::array<double, 3>& giu) {
    if (sgancio_libero_chiesto_ && baie_aperte() && !schianto_) {
        sgancio_libero_chiesto_ = false;
        serie_.attiva = serie_.restano > 0;
        serie_.prossimo_s = 0.0;
    }
    if (!serie_.attiva) return;
    if ((serie_.prossimo_s -= 1.0 / 60.0) > 1e-9) return;
    // la prossima bomba: dalla baia della stazione; fra le laterali, da quella che ne ha di più (L1 a pari)
    int baia = serie_.baia;
    if (baia >= 2) baia = vive_[3] > vive_[2] ? 3 : 2;
    const auto i = static_cast<std::size_t>(baia);
    const Armeria::Voce* v = armeria_.trova(serie_.arma);
    if (!v || carico_montato_.baie[i].arma != serie_.arma || vive_[i] <= 0) {
        serie_.attiva = false;
        return;
    }
    const DatiArma* d = &v->d;
    if (inerte_) {
        if (const auto it = inerti_.find(v->id); it != inerti_.end()) d = it->second.get();
    } else if (ritardata_ && ha_ritardata(v->d)) {
        auto& q = ritardate_[v->id];
        if (!q) {
            q = std::make_unique<DatiArma>(v->d);
            q->sp.tipo = TipoSpoletta::ritardo;
            q->sp.ritardo = RITARDATA_S;
        }
        d = q.get();
    }
    const auto& s = aereo_.stato();
    Ordigno b;
    b.d = d;
    b.id = ++bombe_lanciate_;
    armi_sganciate_.push_back(d->nome);   // 1.9.0
    b.seme = static_cast<std::uint64_t>(b.id);
    b.massa = d->massa;
    b.x = s.x + giu[0] * BAIA_M, b.y = s.y + giu[1] * BAIA_M, b.z = s.z + giu[2] * BAIA_M;
    b.vx = vel[0] + giu[0] * eiettore_m_s(*d), b.vy = vel[1] + giu[1] * eiettore_m_s(*d), b.vz = vel[2] + giu[2] * eiettore_m_s(*d);
    bombe_.push_back(b);
    --vive_[i];
    applica_carico();
    const double sul_terreno = s.z - terreno_.quota(s.x, s.y);
    const Designato des = designato_terra();   // 0.81: le bombe guardano il designato di terra, quello di sempre
    std::string dove;
    if (des.valido && impatto_) dove = " · SCARTO " + numero(std::hypot((*impatto_)[0] - des.x, (*impatto_)[1] - des.y), 0) + " M";
    annota("SGANCIO " + v->d.nome + " N. " + std::to_string(b.id) + " · " + baie_.baie[i].nome + " · QUOTA " + numero(sul_terreno, 0) + " M" + (inerte_ ? " · НЕВЗРЫВ" : "") + dove);
    segna("SGANCIO");
    if (chiudi_baie_tra_ >= 0.0) chiudi_baie_tra_ = 1.0;
    if (--serie_.restano <= 0) serie_.attiva = false;
    else serie_.prossimo_s = INTERVALLO_SERIE_S;
}

void VoloProva::calcola_consenso_libera() {
    // Lo sgancio di adesso, con la bomba del gioco: dritti finché le baie sono aperte, poi la caduta nell'aria del calcolatore (vento misurato).
    // ПР se cade entro CONSENSO_LIBERA_M dal designato. Una previsione, come l'indice: non sa del vento vero né di come cambia sotto
    consenso_libera_ = false;
    lungo_libera_ = 1e9;
    const DatiArma* d = arma_indice();
    const Designato des = designato_terra();
    if (!d || !des.valido || !avionica_.funziona(Avionica::calcolatore) || schianto_) return;
    const auto& s = aereo_.stato();
    const auto vel = aereo_.verso_mondo({s.u, s.v, s.w}), giu = aereo_.verso_mondo({0, 0, 1});
    const auto w = vento_mis_.vento();
    const double attesa = sgancio_libero_chiesto_ ? std::max(baie_moto_, 0.0) : attesa_baie();
    // al suolo: l'aria più il vento che il calcolatore crede
    const double x = s.x + (vel[0] + w[0]) * attesa, y = s.y + (vel[1] + w[1]) * attesa, z = s.z + vel[2] * attesa;
    const std::array<double, 3> p0{x + giu[0] * BAIA_M, y + giu[1] * BAIA_M, z + giu[2] * BAIA_M};
    const std::array<double, 3> v0{vel[0] + w[0] + giu[0] * eiettore_m_s(*d), vel[1] + w[1] + giu[1] * eiettore_m_s(*d), vel[2] + giu[2] * eiettore_m_s(*d)};
    // lontano non si conta: oltre 12 km in pianta dal designato
    if (std::hypot(des.x - s.x, des.y - s.y) > 12000.0) return;
    const auto p = Balistica::impatto_balistico(*d, p0, v0, ambito_misurato());
    // lungo e di traverso alla rotta al suolo: positivo, la bomba cadrebbe oltre il designato, o alla sua destra
    const double ge = vel[0] + w[0], gn = vel[1] + w[1], g = std::max(std::hypot(ge, gn), 1.0);
    const double lungo = ((p[0] - des.x) * ge + (p[1] - des.y) * gn) / g, lato = ((p[0] - des.x) * gn - (p[1] - des.y) * ge) / g;
    lungo_libera_ = lungo;
    consenso_libera_ = std::abs(lungo) < CONSENSO_LIBERA_M && std::abs(lato) < CONSENSO_LATERALE_M;
}

}  // namespace prizrak

namespace prizrak {

void VoloProva::disegna_puntamento(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a, const SituazioneAttacco& o) {
    // Solo disegno (08 §5.1): il cursore in ATT-ZEM, la marca della bomba libera con la linea al designato, ПР e ОТВ, la sorgente della
    // distanza (Л laser, В quota, С griglia), il riquadro del ВПУ e la griglia. ПР e ОТВ sono stato del passo: qui si leggono soltanto
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    const auto proietta = [&](const std::array<double, 3>& p, int& sx, int& sy) {
        const V3 q = cam.in_camera({p[0], p[1], p[2]});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return true;
    };
    const auto dal_corpo = [&](double az, double el, int& sx, int& sy) {
        const double ce = std::cos(el * G);
        const auto d = corpo_a_mondo(a.prua, a.becc, a.rollio, {ce * std::cos(az * G), ce * std::sin(az * G), -std::sin(el * G)});
        return proietta({a.x + d[0] * 1000.0, a.y + d[1] * 1000.0, a.z + d[2] * 1000.0}, sx, sy);
    };
    t.imposta_ritaglio(r);
    const ModoHud m = modo_hud();
    if (m == ModoHud::setka) {
        // la griglia (сетка): in millesimi, centrata sull'asse, ogni 10 con la tacca lunga ogni 50. Un millesimo è 0,06°
        int ax = cx, ay = cy;
        dal_corpo(0.0, 0.0, ax, ay);
        int ux = ax, uy = ay;
        dal_corpo(0.0, -50.0 * 0.06, ux, uy);
        const int passo = std::max(std::abs(uy - ay) / 5, 2);
        for (int k = -6; k <= 6; ++k) {
            const int lung = k % 5 == 0 ? 4 : 2;
            t.linea_orizzontale(ax - lung, ax + lung, ay + k * passo, verde);
            t.linea_verticale(ax + k * passo, ay - lung, ay + lung, verde);
        }
        fosforo_.disegna(t, ax + 6 * passo + 4, ay - 3, "С", verde, Allinea::sinistra);
        t.togli_ritaglio();
        return;
    }
    if (m == ModoHud::vpu) {
        // il primo scatto: il modo del cannone coi colpi, e lo sportello. 0.80.1 (D39): due righe di stato, in basso a destra; i colpi in quarti
        // stanno accanto all'arma, in alto a sinistra. Fino alla 0.80.0 era un riquadro al centro, sopra la scala di beccheggio
        static constexpr const char* MODI[3] = {"ОТСЕЧКА", "АВТ", "УЧЕБ."};
        hud_stato_prima_.push_back({std::string("ВПУ ") + MODI[std::clamp(modo_cannone_, 0, 2)] + " " + std::to_string(colpi_cannone()), chiaro, 0});
        hud_stato_prima_.push_back({std::string("SPORT. ") + (sportello_modo_ == 0 ? "CH" : sportello_modo_ == 1 ? "AUT" : "APR") + (vpu_pronto() ? "" : vpu_ ? " VPU " + numero(VPU_S - vpu_s_, 0) : " VPU SP"), verde, 0});
    }
    if (m == ModoHud::att_zem && avionica_.funziona(Avionica::hud)) {
        // il cursore di designazione: un quadrato aperto; più chiaro se c'è una voce sotto
        int sx = cx, sy = cy;
        if (dal_corpo(cursore_.az, cursore_.el, sx, sy)) {
            // 0.77.1: negli angoli bassi del campo la proiezione porta il quadrato un punto sotto il vetro: resta tutto dentro, come i rombi del ПРГ
            if (regole_.correzioni_0771) sx = std::clamp(sx, r.x + 7, r.x + r.w - 8), sy = std::clamp(sy, r.y + 7, r.y + r.h - 8);
            quadrato_cursore_ = {sx - 7, sy - 7, 15, 15};
            const std::uint8_t col = voce_cursore_ >= 0 ? chiaro : verde;
            for (const int ox : {-1, 1})
                for (const int oy : {-1, 1}) {
                    t.linea_orizzontale(std::min(sx + ox * 7, sx + ox * 3), std::max(sx + ox * 7, sx + ox * 3), sy + oy * 7, col);
                    t.linea_verticale(sx + ox * 7, std::min(sy + oy * 7, sy + oy * 3), std::max(sy + oy * 7, sy + oy * 3), col);
                }
            if (al_cursore_) t.pixel(sx, sy, col);
        }
    }
    // la marca della bomba libera: dove cadrebbe adesso, col vento che il calcolatore conosce; la linea al designato
    const Designato des = designato_terra();
    const DatiArma* di = arma_indice();
    const bool libera = di && !kab_scelta() && impatto_;
    if (libera) {
        int ix = 0, iy = 0;
        if (proietta(*impatto_, ix, iy)) {
            for (int k = 0; k < 16; ++k) {
                const double an = k * std::numbers::pi / 8.0;
                t.pixel(ix + static_cast<int>(std::lround(5.0 * std::cos(an))), iy + static_cast<int>(std::lround(5.0 * std::sin(an))), verde);
            }
            t.pixel(ix, iy, verde);
            int bx = 0, by = 0;
            if (des.valido && proietta({des.x, des.y, des.z}, bx, by))
                for (int k = 1; k < 12; k += 2)
                    t.linea(ix + (bx - ix) * k / 12, iy + (by - iy) * k / 12, ix + (bx - ix) * (k + 1) / 12, iy + (by - iy) * (k + 1) / 12, verde);
        }
        // 0.80.1: nella zona del tiro. L'arma è scritta in alto a sinistra: qui resta la caduta («FAB-500 M-62 15,6 S» fino alla 0.80.0)
        riga_tiro("CADUTA " + numero(caduta_s_, 1) + " S", verde);
        if (des.valido) {
            const double dl = std::hypot((*impatto_)[0] - des.x, (*impatto_)[1] - des.y);
            riga_tiro("SCARTO " + numero(dl, 0) + " M", verde);
        } else {
            riga_tiro("NESSUN DESIGNATO", verde);
        }
        if (!armamento_) riga_tiro("ARM. DISINSERITO", verde);
    }
    // ПР lampeggia, ОТВ fisso. 0.80.1: sotto l'arma, in alto a sinistra (fino alla 0.80.0 al centro, sopra la scala di beccheggio). La sorgente
    // della distanza del designato (Л laser, В quota, С griglia) è una riga di stato
    if (pr_ && (passi_ / 10) % 2 == 0) hud_pr_ = true;
    if (otv_) hud_otv_ = true;
    if (m == ModoHud::att_zem && (des.valido || libera || o.obiettivo)) {
        const char* sorgente = macchia_ ? "Л" : avionica_.funziona(Avionica::radioaltimetro) ? "В" : "С";
        riga_stato(std::string("DIST. ") + sorgente, verde);
    }
    // 0.79: la mira del cannone, quando è lui che si punta
    if (cannone_attivo() && mira_.attiva && avionica_.funziona(Avionica::hud)) disegna_mira_cannone(t, cam, r, a);
    // la frase della voce di bordo, finché si dice: nella sua riga, l'ultima a destra (0.80.1)
    if (voce_.adesso() >= 0 && static_cast<double>(passi_) / 60.0 < voce_.fino()) hud_voce_ = testo_frase(static_cast<Frase>(voce_.adesso()));
    t.togli_ritaglio();
    if (m == ModoHud::prg && avionica_.funziona(Avionica::hud)) disegna_prg(t, cam, r);   // 0.77: i radar che sente il localizzatore
    if (m == ModoHud::att_voz && regole_.sensori_078 && sensori_dati_ && avionica_.funziona(Avionica::hud)) disegna_aria(t, cam, r, a);   // 0.78: IRST e modi vicini
}

}  // namespace prizrak

namespace prizrak {

std::array<EtichettaMfd, 10> VoloProva::etichette_arma_076() const {
    // 08 §5.2: ARMA (la stazione dopo), BAIA, MODO, SPOL., TV; sotto ВЗРЫВ–НЕВЗРЫВ, il modo del cannone, ВПУ, ВОЗД.–ЗЕМЛЯ, PAG
    static constexpr const char* QUANTE[4] = {"1", "2", "4", "TUT"};
    static constexpr const char* MODI[3] = {"ОТС", "АВТ", "УЧБ"};
    std::array<EtichettaMfd, 10> e{};
    const ArmaScelta a = arma_scelta();
    const bool libera = a.v && (a.v->d.tipo == TipoArma::bomba || a.v->d.tipo == TipoArma::frenata);
    const bool baie = baie_aperte_ || baie_moto_ > 0.0;
    e[0] = {"ARMA", 1, "STAZIONE"};
    e[1] = {"BAIA", baie ? 2 : 1, ""};
    e[2] = {std::string("М") + QUANTE[std::clamp(modo_sgancio_, 0, 3)], libera ? 1 : 0, "MODO"};
    // 0.77: per le TV il tasto è AGG. ARMA (acceso col cercatore); per i missili laser dice se il cercatore ha la macchia
    if (regole_.guidate_077 && a.v && (famiglia(a.v->d) == Famiglia::tv || famiglia(a.v->d) == Famiglia::laser_prima))
        e[2] = {"AGG", cercatore_.stato == CercatoreArma::Stato::agganciato ? 2 : famiglia(a.v->d) == Famiglia::tv ? 1 : 0, "AGG. ARMA"};
    e[3] = {ritardata_ ? "ЗАМ" : "МГН", libera && ha_ritardata(a.v->d) ? (ritardata_ ? 2 : 1) : 0, "SPOLETTA"};
    e[4] = {"TV", 1, ""};
    e[5] = {inerte_ ? "НЕВ" : "ВЗР", libera ? (inerte_ ? 2 : 1) : 0, "ВЗРЫВ"};
    e[6] = {MODI[std::clamp(modo_cannone_, 0, 2)], 1, "CANNONE"};
    e[7] = {"ВПУ", vpu_ ? 2 : 1, "ВПУ"};
    e[8] = {aria_ ? "ВОЗ" : "ЗЕМ", 1, "ВОЗД.–ЗЕМЛЯ"};
    e[9] = {"PAG", 1, ""};
    return e;
}

void VoloProva::conta_fuori_pagina(int x, int y, const std::string& s, Allinea al) {
    const int w = fosforo_.misura(s), sx = al == Allinea::sinistra ? x : al == Allinea::centro ? x - w / 2 : x - w;
    if (sx < 0 || sx + w > pagina_tela_.larghezza() || y < 0 || y + fosforo_.altezza() > pagina_tela_.altezza()) ++fuori_pagina_;
}

void VoloProva::pagina_arma_076() {
    // La pagina ARMA vera (08 §5.2): per stazione il simbolo di presenza (pieno) e di prontezza (lampeggia quando è la scelta e c'è ПР);
    // l'arma, la spoletta, il modo e l'intervallo; il cannone con colpi, nastro, modo, sportello; ПР, ОТВ e il vento che il calcolatore conosce
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        conta_fuori_pagina(x, y, s, al);
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    t.riempi(static_cast<std::uint8_t>(C));
    const ArmaScelta a = arma_scelta();
    const int st = std::clamp(stazione(), 0, 3);
    static constexpr const char* STAZ[4] = {"B1", "B2", "L", "CAN"};
    // le quattro stazioni in alto
    for (int i = 0; i < 4; ++i) {
        const int x = 4 + i * 31;
        int n = 0;
        if (i < 2 && baie_dati_) n = vive_[static_cast<std::size_t>(i)];
        else if (i == 2 && baie_dati_) n = vive_[2] + vive_[3];
        else if (i == 3) n = colpi_cannone();
        else if (!baie_dati_) n = i == 0 ? (kab_rimaste_ >= 2) : (kab_rimaste_ >= 1);
        const bool scelta = i == st;
        const bool pronta = scelta && pr_ && (passi_ / 10) % 2 == 0;
        if (n > 0) t.rettangolo_pieno(x, 4, 6, 6, static_cast<std::uint8_t>(C + (pronta ? 7 : 5)));
        else t.cornice(x, 4, 6, 6, static_cast<std::uint8_t>(C + 3));
        scrivi(x + 8, 3, STAZ[i], scelta ? 7 : 4);
        if (scelta) t.linea_orizzontale(x, x + 26, 12, static_cast<std::uint8_t>(C + 6));
    }
    if (a.cannone && cannone_attivo()) {
        pagina_arma_cannone();   // 0.79: il cannone completo
        return;
    }
    if (a.cannone) {
        static constexpr const char* MODI[3] = {"ОТСЕЧКА 15", "АВТ 3/4", "УЧЕБ. 7"};
        const int colpi = baie_dati_ ? carico_montato_.colpi : 0;
        std::string nastro = baie_dati_ ? carico_montato_.nastro : "misto";
        for (auto& ch : nastro) ch = static_cast<char>(ch == '_' ? ' ' : (ch >= 'a' && ch <= 'z' ? ch - 32 : ch));
        scrivi(4, 17, "GSH-301 " + std::to_string(colpi) + " COLPI", 7);
        scrivi(4, 27, "NAS. " + nastro, 6);
        scrivi(4, 37, MODI[std::clamp(modo_cannone_, 0, 2)], 6);
        scrivi(4, 47, std::string("SPORT. ") + (sportello_modo_ == 0 ? "CHIUSO" : sportello_modo_ == 1 ? "AUTO" : "APERTO"), 6);
        scrivi(4, 57, vpu_pronto() ? "ВПУ PRONTO" : vpu_ ? "ВПУ " + numero(VPU_S - vpu_s_, 0) + " S" : "ВПУ SPENTO", vpu_pronto() ? 7 : 5);
        scrivi(4, 67, aria_ ? "ВОЗД." : "ЗЕМЛЯ", 6);
        scrivi(4, 77, "TIRO: NON COLLEGATO", 3);
        return;
    }
    if (!a.v) {
        scrivi(64, 40, "NESSUNA ARMA", 6, Allinea::centro);
        return;
    }
    const DatiArma& d = a.v->d;
    scrivi(4, 17, d.nome + " ×" + std::to_string(in_stazione(a)), 7);
    const bool libera = d.tipo == TipoArma::bomba || d.tipo == TipoArma::frenata;
    const bool kab = kab_scelta();
    if (!libera && !kab && regole_.guidate_077 && famiglia(d) != Famiglia::nessuna) {
        // 0.77: le guidate. Il cercatore e perché non vede, la baia, la distanza contro le portate, la quota
        const Famiglia f = famiglia(d);
        const auto& s = aereo_.stato();
        const double h = s.z - terreno_.quota(s.x, s.y);
        static constexpr const char* STATI[4] = {"SPENTO", "CERCA", "AGGANCIA", "AGGANCIATO"};
        if (f == Famiglia::antiradar) {
            const auto sb = sottobande_localizzatore(carico_montato_);
            const int acceso = localizzatore_acceso();
            scrivi(4, 27, "TESTA " + testa_baia(a.baia) + " · LOC " + (acceso == 0 ? std::string("SP") : acceso == 3 ? sb[0] + "+" + sb[1] : sb[static_cast<std::size_t>(acceso - 1)]), 6);
            const Emettitore* e = emettitore_ >= 0 ? localizzatore_.trova(emettitore_) : nullptr;
            if (!e) scrivi(4, 37, "NESSUN RADAR", 3);
            else scrivi(4, 37, "RADAR BANDA " + e->banda + (copre(dati_loc_.bande, testa_baia(a.baia), e->f_ghz) ? "" : " NO"), copre(dati_loc_.bande, testa_baia(a.baia), e->f_ghz) ? 7 : 3);
            scrivi(4, 47, "D " + (e && e->distanza_m > 0.0 ? numero(e->distanza_m / 1000.0, 0) : std::string("--")) + " / MAX " + numero(massima_kh58_m(h) / 1000.0, 0) + " KM", 6);
        } else {
            std::string riga = std::string("CERC ") + STATI[static_cast<int>(cercatore_.stato)];
            if (f == Famiglia::laser_prima) riga += " K" + std::to_string(codice_baia(a.baia));
            scrivi(4, 27, riga, cercatore_.stato == CercatoreArma::Stato::agganciato ? 7 : 6);
            scrivi(4, 37, cercatore_.motivo.empty() ? std::string(baie_aperte() ? "BAIA APERTA" : "BAIA CHIUSA") : cercatore_.motivo, cercatore_.motivo.empty() ? 6 : 3);
            const double dist = cercatore_.stato == CercatoreArma::Stato::spento ? -1.0 : std::sqrt((cercatore_.x - s.x) * (cercatore_.x - s.x) + (cercatore_.y - s.y) * (cercatore_.y - s.y) + (cercatore_.z - s.z) * (cercatore_.z - s.z));
            scrivi(4, 47, "D " + (dist >= 0.0 ? numero(dist / 1000.0, 1) : std::string("--")) + " / " + numero(d.portata_min / 1000.0, 0) + "-" + numero(d.portata_max / 1000.0, 0) + " KM", 6);
        }
        scrivi(4, 57, "QUOTA " + numero(h, 0) + " M", h >= d.quota_min && h <= d.quota_max ? 6 : 3);
        if (f == Famiglia::laser_prima) scrivi(4, 67, "LASER K" + std::to_string(codice_laser_) + (laser_ ? " ACCESO" : " SPENTO"), laser_ ? 6 : 3);
        if (pr_) scrivi(124, 67, "ПР", 7, Allinea::destra);
        return;
    }
    if (!libera && !kab && aria_aria_c_e() && dati_aa_.trova(a.v->id) && famiglia_aa(d) != FamigliaAA::nessuna) {
        pagina_arma_aria(a);   // 0.81: i missili aria-aria
        return;
    }
    if (!libera && !kab) {
        scrivi(4, 30, "NON ANCORA COLLEGATA", 3);
        return;
    }
    static constexpr const char* QUANTE[4] = {"1", "2", "4", "TUTTE"};
    if (libera) {
        scrivi(4, 27, std::string(inerte_ ? "НЕВЗРЫВ" : "ВЗРЫВ") + " · " + (ritardata_ && ha_ritardata(d) ? "ЗАМ." : "МГН."), 6);
        scrivi(4, 37, std::string("SERIE ") + QUANTE[std::clamp(modo_sgancio_, 0, 3)] + (modo_sgancio_ > 0 ? " · 0,1 S" : ""), 6);
    } else {
        scrivi(4, 27, std::string("LASER ") + (laser_auto_ ? "DA T-12" : "A MANO"), 6);
        scrivi(4, 37, "UNA PER VOLTA", 6);
    }
    const auto& s = aereo_.stato();
    const Designato des = designato_terra();
    if (des.valido) scrivi(4, 47, "BER " + std::string(nome_sorgente(des.da)).substr(0, 3) + " " + numero(std::hypot(des.x - s.x, des.y - s.y) / 1000.0, 1) + " KM", 6);
    else scrivi(4, 47, "NESSUN DESIGNATO", 3);
    const double sul_terreno = s.z - terreno_.quota(s.x, s.y);
    const double h_sic = d.tipo == TipoArma::bomba ? quota_sicurezza_m(d.esplosivo) : 0.0;
    scrivi(4, 57, "QUOTA " + numero(sul_terreno, 0) + (h_sic > 0.0 ? " / " + numero(h_sic, 0) + " M" : " M"), 6);
    if (impatto_) scrivi(4, 67, "CADUTA " + numero(caduta_s_, 1) + " S", 6);
    // il vento del calcolatore: da dove viene, in gradi, e quanto; senza Doppler non lo sa
    if (vento_mis_.noto()) {
        const auto w = vento_mis_.vento();
        const double da = std::fmod(std::atan2(-w[0], -w[1]) / G + 360.0, 360.0);
        scrivi(4, 77, "VENTO " + numero(da, 0) + "° " + numero(std::hypot(w[0], w[1]), 0) + " M/S", 6);
    } else {
        scrivi(4, 77, "VENTO --", 3);
    }
    if (pr_) scrivi(124, 67, "ПР", 7, Allinea::destra);
    if (otv_) scrivi(124, 77, "ОТВ", 7, Allinea::destra);
}

}  // namespace prizrak
